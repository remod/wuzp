#pragma once

#include <ostream>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include "wuzp/core/MatrixSize.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"

namespace wuzp {

//! \addtogroup value_matrices
//! @{

namespace internal {

// The checks of a conversion of values into the values ValuesT_. A conversion that passes them is implicit, e.g. of an
// unevaluated sum into a value matrix, and the others are explicit, so that type traits such as std::is_convertible report them
// as invalid and overloads such as f(VectorInA) and f(VectorInB) are not ambiguous, and a direct initialization fails with the
// static_assert of the failed check. They are concepts, and the definition of ConvertsImplicitlyToValues, the concept that the
// implicit converting constructor requires, lists them: Clang's notes of a failed copy initialization expand it into them, so
// that they name the failed check, e.g. "because 'RowsMatch<...>' evaluated to false" (see "Invalid conversions are explicit" in
// DESIGN.md).
template <typename ValuesT_, typename ValuesOtherT_>
concept RowsMatch = Rows<typename ValuesT_::MatrixSizeT>::value == Rows<typename ValuesOtherT_::MatrixSizeT>::value;
template <typename ValuesT_, typename ValuesOtherT_>
concept ColsMatch = Cols<typename ValuesT_::MatrixSizeT>::value == Cols<typename ValuesOtherT_::MatrixSizeT>::value;

//! Whether a FromT_ converts implicitly into the values ValuesT_: values of the same size, e.g. an unevaluated sum.
template <typename ValuesT_, typename FromT_>
concept ConvertsImplicitlyToValues = AnyValuesWrapper<FromT_> && RowsMatch<ValuesT_, FromT_> && ColsMatch<ValuesT_, FromT_>;

}  // namespace internal

/**
 * Wrapper for the actual implementation of a value container.
 * This is required as some libraries, e.g. Eigen, use different types for matrices and expressions, but we want a single trait
 * specialization to catch all of them. We cannot use CRTP, as we need this wrapper for unambiguous template specialization.
 * @tparam ImplementationT_ ImplementationT of the values.
 */
template <AnyMatrixSize MatrixSizeT_, ArithmeticValue ValueT_, typename ImplementationT_>
class ValuesWrapper {
 public:
  using MatrixSizeT = MatrixSizeT_;
  using ValueT = ValueT_;
  using ImplementationT = std::decay_t<ImplementationT_>;
  using ThisT = ValuesWrapper<MatrixSizeT, ValueT, ImplementationT>;

  ValuesWrapper() { ReserveMemory<ImplementationT_, MatrixSizeT_>::run(implementation_); }

  //! Copies the values. The copy never shares them with the original, also with backends whose matrices share their values
  //! when they are copy constructed, e.g. Blitz++ (see Copy).
  ValuesWrapper(const ValuesWrapper& other) : implementation_(copyImplementation(other.implementation_)) {}
  //! Moves the values. A moved-from object may be empty with some backends, e.g. Blitz++ (see Move): it can only be assigned to
  //! or destroyed.
  ValuesWrapper(ValuesWrapper&& other) noexcept
      : implementation_(Move<AccessImplementation<ImplementationT>>::construct(other.implementation_)) {}
  //! Only evaluated values can be assigned to: an unevaluated value, e.g. the lazy sum of two matrices of the backend, refers to
  //! its operands, so assigning to it would write into them (Blitz++) or does not compile (Eigen).
  ValuesWrapper& operator=(const ValuesWrapper& other) {
    if (this != &other) {
      *this = ValuesWrapper(other);
    }
    return *this;
  }
  ValuesWrapper& operator=(ValuesWrapper&& other) noexcept {
    static_assert(std::is_same_v<ImplementationT, typename Evaluate<AccessImplementation<ImplementationT>>::type>,
                  "Unevaluated values cannot be assigned to. Evaluate them first.");
    if (this != &other) {
      Move<AccessImplementation<ImplementationT>>::assign(implementation_, other.implementation_);
    }
    return *this;
  }
  ~ValuesWrapper() = default;

  // Copies and moves are left to the constructors above, see internal::CopiesOrMoves.
  //! Converts similar values of the same size, e.g. an unevaluated sum, implicitly (see internal::ConvertsImplicitlyToValues).
  template <typename T0>
    requires(!internal::CopiesOrMoves<ValuesWrapper, T0> && internal::ConvertsImplicitlyToValues<ThisT, std::remove_cvref_t<T0>>)
  // NOLINTNEXTLINE(google-explicit-constructor)
  ValuesWrapper(T0&& t0) : ValuesWrapper(internal::FromSimilar{}, std::forward<T0>(t0)) {}
  /**
   * Constructs the values from their elements, row by row, whatever the storage order of the backend, or from a matrix or an
   * expression of the implementation, i.e. anything that the implementation is constructible from, e.g. an Eigen::Vector3d for
   * wuzp_eigen::ValueMatrix<double, 3, 1> (see getImplementation()), which it copies, and converts values of another size
   * explicitly, which fails with the static_assert of the failed check. A pointer or a C array is rejected: Eigen would read it
   * column by column, and as far as the matrix reaches. A Blitz++ array, whose size is only known at run time, of another size
   * throws std::invalid_argument (see HasMatrixSize). The size of a dynamic Eigen matrix is only checked by the assertions of
   * Eigen in its debug builds.
   */
  template <typename T0, typename... Ts>
    requires(!internal::IsSpecialization<T0, internal::Tag>::value && !internal::CopiesOrMoves<ValuesWrapper, T0, Ts...> &&
             (sizeof...(Ts) != 0 || !internal::ConvertsImplicitlyToValues<ThisT, std::remove_cvref_t<T0>>))
  explicit ValuesWrapper(T0&& t0, Ts&&... ts)
      : ValuesWrapper(typename internal::GetTag<ThisT, T0, Ts...>::type{}, std::forward<T0>(t0), std::forward<Ts>(ts)...) {}
  //! \cond
  //! The values of the result of a trait of the value matrix backend, e.g. of Sum<AccessImplementation<...>>::value(), only for the
  //! operations of the core, whose tag is internal: the results of the traits do not share the values of their operands (see
  //! internal::FromResult), so the result is moved, rather than copied like a matrix that a caller passes to the constructor above.
  ValuesWrapper(internal::FromResult /*tag*/, ImplementationT&& result)
      : implementation_(Move<AccessImplementation<ImplementationT>>::construct(result)) {}
  //! \endcond

  //! Values that are all zero.
  static ThisT zero() {
    ThisT result;
    Zero<AccessImplementation<ImplementationT>>::run(result.implementation_);
    return result;
  }

  //! Random values, uniformly distributed in [-1, 1].
  static ThisT random() {
    static_assert(std::is_floating_point_v<ValueT>, "Random values are only supported for floating point types.");
    ThisT result;
    Random<AccessImplementation<ImplementationT>>::run(result.implementation_);
    return result;
  }

  //! The element in the row RowIdV_ and the column ColIdV_, which are checked at compile time.
  template <int RowIdV_, int ColIdV_>
  auto get() const {
    static_assert(internal::RequireElementInRange<MatrixSizeT, RowIdV_, ColIdV_>::value);
    return Coefficient<AccessImplementation<ImplementationT>>::get(implementation_, RowIdV_, ColIdV_);
  }

  //! The element with the single index IdV_ of values of dimension 0 or 1: the row of a column, the column of a row, or 0 for
  //! 1x1 values (see internal::vectorElementRowId()). It is checked at compile time, like the row and the column of
  //! get<RowIdV_, ColIdV_>().
  template <int IdV_>
  auto get() const
    requires(Dimension<ThisT>::value <= 1)
  {
    return get<internal::vectorElementRowId<ThisT>(IdV_), internal::vectorElementColId<ThisT>(IdV_)>();
  }

  auto get() const
    requires(Dimension<ThisT>::value == 0)
  {
    return get<0, 0>();
  }

  auto get(int rowId, int colId) const { return Coefficient<AccessImplementation<ImplementationT>>::get(implementation_, rowId, colId); }

  //! The element with the single index id of values of dimension 0 or 1, like get<IdV_>(), but with an index known at run time.
  auto get(int id) const
    requires(Dimension<ThisT>::value <= 1)
  {
    return get(internal::vectorElementRowId<ThisT>(id), internal::vectorElementColId<ThisT>(id));
  }

  //! Sets the element in the row RowIdV_ and the column ColIdV_, which are checked at compile time, and converts it like
  //! set(rowId, colId, value).
  template <int RowIdV_, int ColIdV_, typename ValueOtherT_>
  ThisT& set(ValueOtherT_ value) {
    static_assert(internal::RequireElementInRange<MatrixSizeT, RowIdV_, ColIdV_>::value);
    return set(RowIdV_, ColIdV_, value);
  }

  //! Sets the element with the single index IdV_ of values of dimension 0 or 1 (see get<IdV_>()), which is checked at compile
  //! time, and converts it like set(rowId, colId, value).
  template <int IdV_, typename ValueOtherT_>
  ThisT& set(ValueOtherT_ value)
    requires(Dimension<ThisT>::value <= 1)
  {
    return set<internal::vectorElementRowId<ThisT>(IdV_), internal::vectorElementColId<ThisT>(IdV_)>(value);
  }

  template <typename ValueOtherT_>
  ThisT& set(ValueOtherT_ value)
    requires(Dimension<ThisT>::value == 0)
  {
    return set<0, 0>(value);
  }

  //! Sets an element. Like the elements of the constructor, it is converted into the value type only if their common type is the
  //! value type (see internal::isConvertedToValueType), e.g. an int for double values, but not a double for int values, which could
  //! truncate it.
  template <typename ValueOtherT_>
  ThisT& set(int rowId, int colId, ValueOtherT_ value) {
    static_assert(internal::isConvertedToValueType<ValueOtherT_, ValueT>,
                  "The common type of the element and the value type is not the value type, e.g. a double element with int values.");
    Coefficient<AccessImplementation<ImplementationT>>::set(implementation_, rowId, colId, static_cast<ValueT>(value));
    return *this;
  }

  //! Sets the element with the single index id of values of dimension 0 or 1, like set<IdV_>(value), but with an index known at
  //! run time.
  template <typename ValueOtherT_>
  ThisT& set(int id, ValueOtherT_ value)
    requires(Dimension<ThisT>::value <= 1)
  {
    return set(internal::vectorElementRowId<ThisT>(id), internal::vectorElementColId<ThisT>(id), value);
  }

  // NOLINTNEXTLINE(google-explicit-constructor)
  operator typename GetValue<ThisT>::type() const
    requires(Dimension<ThisT>::value == 0)
  {
    return get<0, 0>();
  }

  /**
   * Whether the values are approximately equal to the other values: relatively, like Eigen's isApprox(), ||a - b|| <= precision
   * min(||a||, ||b||) in the Frobenius norm (see Comparison::approxEqual()). Integers compare exactly, whatever the precision,
   * like with Eigen's isApprox() (isApprox_selector in https://gitlab.com/libeigen/eigen/-/blob/master/Eigen/src/Core/Fuzzy.h):
   * the squares of their differences, which the relative comparison sums, overflow, e.g. 65536^2 is 0 in 32-bit unsigned
   * integers, so that 0 and 65536 would be approximately equal. Values of different types, which only some backends accept, e.g.
   * Blitz++, compare exactly if either of them is an integer.
   */
  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  bool isApprox(const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other,
                [[maybe_unused]] const ValueT precision = Precision<ValueT>::value()) const {
    if constexpr (std::is_integral_v<ValueT> || std::is_integral_v<ValueOtherT_>) {
      return *this == other;
    } else {
      return Comparison<AccessImplementation<ImplementationT>, AccessImplementation<ImplementationOtherT_>>::approxEqual(
          implementation_, other.getImplementation(), precision);
    }
  }

  // The member functions and operators return evaluated results, which do not refer to their operands, so that they can be
  // stored, e.g. in `auto` variables. The traits, e.g. Block<ThisT, ...>::type, are the lazy types they evaluate.

  template <int BlockRowIdV_, int BlockColIdV_, int BlockRowsV_, int BlockColsV_>
  auto getBlock() const {
    return typename Block<ThisT, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_>::type(
               internal::FromResult{},
               Block<AccessImplementation<ImplementationT>, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_>::value(implementation_))
        .evaluate();
  }

  auto transpose() const {
    return typename Transpose<ThisT>::type{internal::FromResult{}, Transpose<AccessImplementation<ImplementationT>>::value(implementation_)}
        .evaluate();
  }

  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  auto innerProduct(const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other) const {
    return
        typename InnerProduct<ThisT, ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>>::type(
            internal::FromResult{}, InnerProduct<AccessImplementation<ImplementationT>, AccessImplementation<ImplementationOtherT_>>::value(
                                        implementation_, other.getImplementation()))
            .evaluate();
  }

  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  auto outerProduct(const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other) const {
    return
        typename OuterProduct<ThisT, ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>>::type(
            internal::FromResult{}, OuterProduct<AccessImplementation<ImplementationT>, AccessImplementation<ImplementationOtherT_>>::value(
                                        implementation_, other.getImplementation()))
            .evaluate();
  }

  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  auto dotProduct(const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other) const {
    // Reuse the innerProduct instead of delegating it to the implementation.
    return typename DotProduct<ThisT, ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>>::type(
        transpose().innerProduct(other));
  }

  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  auto crossProduct(const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other) const {
    return
        typename CrossProduct<ThisT, ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>>::type(
            internal::FromResult{}, CrossProduct<AccessImplementation<ImplementationT>, AccessImplementation<ImplementationOtherT_>>::value(
                                        implementation_, other.getImplementation()))
            .evaluate();
  }

  auto norm() const { return Norm<AccessImplementation<ImplementationT>>::value(implementation_); }
  auto squaredNorm() const { return SquaredNorm<AccessImplementation<ImplementationT>>::value(implementation_); }
  auto determinant() const { return Determinant<AccessImplementation<ImplementationT>>::value(implementation_); }

  //! The matrix inverse of a square matrix, like Eigen's MatrixBase::inverse(). It is rejected for integer matrices, whose inverse
  //! is not an integer matrix in general: a backend would truncate it, e.g. Eigen divides integers (see "Inverses and
  //! determinants" in \design{inverses-and-determinants}), by Inverse<ValuesWrapper<...>>.
  auto inverse() const {
    return typename Inverse<ThisT>::type{internal::FromResult{}, Inverse<AccessImplementation<ImplementationT>>::value(implementation_)}
        .evaluate();
  }
  //! The elementwise reciprocal, like Eigen's ArrayBase::inverse() or MatrixBase::cwiseInverse().
  auto cwiseInverse() const {
    return typename CwiseInverse<ThisT>::type{internal::FromResult{},
                                              CwiseInverse<AccessImplementation<ImplementationT>>::value(implementation_)}
        .evaluate();
  }
  //! The function applied to every element, like Eigen's DenseBase::unaryExpr(): the values function(value), of the same value
  //! type and size. The function, e.g. a lambda, maps a value of the value type to a value of the value type (see CwiseFunction).
  template <typename FunctionT_>
  auto cwiseFunction(const FunctionT_& function) const {
    static_assert(std::is_same_v<std::invoke_result_t<const FunctionT_&, ValueT>, ValueT>,
                  "The function must map a value of the value type to a value of the value type.");
    return typename CwiseFunction<ThisT, FunctionT_>::type{
        internal::FromResult{}, CwiseFunction<AccessImplementation<ImplementationT>, FunctionT_>::value(implementation_, function)}
        .evaluate();
  }

  //! Assigns a copy of a matrix of the value matrix backend, which is checked like by the constructor.
  ThisT& setImplementation(const ImplementationT& implementation) { return *this = ThisT{implementation}; }
  //! The matrix of the value matrix backend, to modify its elements. A matrix whose size is only known at run time, e.g. a Blitz++
  //! array, must keep it: only the constructor and setImplementation() check it.
  ImplementationT& implementation() { return implementation_; }
  /**
   * The matrix of the value matrix backend, e.g. an Eigen::Array with wuzp_eigen and a blitz::Array with wuzp_blitz, to pass the
   * values to code of the backend's library, e.g. `getImplementation().matrix()` for an Eigen::Matrix. The constructor takes it
   * back (see \guide{data-in-and-out/,Data in and out} in the user guide). It refers to the values: copy it before they are
   * destroyed.
   */
  const ImplementationT& getImplementation() const& { return implementation_; }
  //! The matrix of a temporary is moved out of it, which avoids a copy and does not refer to the destroyed temporary.
  ImplementationT getImplementation() && { return Move<AccessImplementation<ImplementationT>>::construct(implementation_); }

  auto evaluate() const& {
    return typename Evaluate<ThisT>::type{internal::FromResult{}, Evaluate<AccessImplementation<ImplementationT>>::value(implementation_)};
  }
  //! Evaluated values of a temporary, e.g. of the result of an operation: if they are evaluated already, they are moved.
  auto evaluate() && {
    if constexpr (std::is_same_v<typename Evaluate<ThisT>::type, ThisT>) {
      return std::move(*this);
    } else {
      return std::as_const(*this).evaluate();
    }
  }

 private:
  template <typename MatrixSizeOtherT_, typename ValueOtherT_, typename ImplementationOtherT_>
  // Allow other implementation types to support lazy evaluation.
  ValuesWrapper(internal::FromSimilar /*tag*/, const ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>& other)
      : implementation_(copyImplementation(other.getImplementation())) {
    using OtherT = ValuesWrapper<MatrixSizeOtherT_, ValueOtherT_, ImplementationOtherT_>;
    static_assert(internal::RowsMatch<ThisT, OtherT>, "Number of rows do not match.");
    static_assert(internal::ColsMatch<ThisT, OtherT>, "Number of cols do not match.");
  }

  //! Constructor for non-arithmetic types, e.g. expressions. The size of the matrix is also checked in release builds, since the
  //! operations would read and write out of the bounds of a matrix of another size, and the check costs nothing for matrices whose
  //! size is part of their type.
  template <typename T0>
    requires(!ArithmeticValue<std::remove_cvref_t<T0>>)
  ValuesWrapper(internal::FromImplementationArgs /*tag*/, T0&& t0) : implementation_(copyImplementation(std::forward<T0>(t0))) {
    if (!HasMatrixSize<AccessImplementation<ImplementationT>, MatrixSizeT>::value(implementation_)) {
      throw std::invalid_argument("The size of the matrix does not match the size of the values.");
    }
  }
  //! Constructor from the elements, row by row. They are converted into the value type, so that Initialize always gets
  //! RowsV_ * ColsV_ values of the value type, as ValueMatrixBackend requires, whatever the types of the arguments, e.g. const
  //! references or integers for floating point values. Like the scalars of operations, an element is only converted if its
  //! common type with the value type is the value type (see internal::isConvertedToValueType), e.g. a double element is rejected for int
  //! values, which could truncate it.
  template <typename T0, typename... Ts>
  ValuesWrapper(internal::FromImplementationArgs /*tag*/, T0&& t0, Ts&&... ts) {
    static_assert(sizeof...(Ts) + 1 == MatrixSizeT::NumElementsV, "Number of arguments does not match size of matrix.");
    static_assert(internal::isConvertedToValueType<std::remove_cvref_t<T0>, ValueT> &&
                      (internal::isConvertedToValueType<std::remove_cvref_t<Ts>, ValueT> && ...),
                  "The common type of the element and the value type is not the value type, e.g. a double element with int values.");
    // Only reports the static_assert above if the number does not match, not also that Initialize takes another number.
    if constexpr (sizeof...(Ts) + 1 == MatrixSizeT::NumElementsV) {
      ReserveMemory<ImplementationT_, MatrixSizeT_>::run(implementation_);
      Initialize<ImplementationT_, internal::HomogeneousTuple<MatrixSizeT::NumElementsV, ValueT>>::run(
          implementation_, static_cast<ValueT>(std::forward<T0>(t0)), static_cast<ValueT>(std::forward<Ts>(ts))...);
    }
  }

  //! An implementation constructed from another one, e.g. from the values of other values or from a matrix that a caller passes.
  //! An object of the same type is copied with Copy, also a temporary or a moved one, so that the values never share their
  //! elements with it, also not with a Blitz++ array that is a view of another one, e.g. its transpose, or whose elements its copies
  //! share. Other types, e.g. expressions or the matrices of the library of the backend, e.g. an Eigen::Vector3d, are converted.
  //! The converted matrix is copied too, since it may keep properties of the expression that the backend does not expect, e.g. a
  //! Blitz++ array those of its operands: indices that do not start at zero. The operations of the core move the results of the
  //! traits instead (see internal::FromResult).
  template <typename ImplementationOtherT_>
  static ImplementationT copyImplementation(ImplementationOtherT_&& other) {
    static_assert(!std::is_pointer_v<std::decay_t<ImplementationOtherT_>>,
                  "A pointer or a C array is not a matrix of the value matrix backend, e.g. Eigen would read it column by column: pass "
                  "its elements row by row, or map it, e.g. with Eigen::Map.");
    if constexpr (std::is_same_v<std::remove_cvref_t<ImplementationOtherT_>, ImplementationT>) {
      return Copy<AccessImplementation<ImplementationT>>::value(other);
    } else {
      return Copy<AccessImplementation<ImplementationT>>::value(ImplementationT(std::forward<ImplementationOtherT_>(other)));
    }
  }

  ImplementationT implementation_;
};

namespace internal {

template <typename... Xs, typename... Ts>
struct GetTag<ValuesWrapper<Xs...>, Ts...> {
 private:
  using first = std::decay_t<std::tuple_element_t<0, std::tuple<Ts...>>>;

 public:
  using type =
      typename IfThenElse<sizeof...(Ts) == 1, typename IfThenElse<AnyValuesWrapper<first>, FromSimilar, FromImplementationArgs>::type,
                          FromImplementationArgs>::type;
};

}  // namespace internal

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct GetValue<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  using type = ValueT_;
};

//! Evaluated values of the same value matrix backend, with another value type and size.
template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_, typename ValueOtherT_, int RowsV_, int ColsV_>
struct Rebind<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>, ValueOtherT_, RowsV_, ColsV_> {
  using type = ValuesWrapper<MatrixSize<RowsV_, ColsV_>, ValueOtherT_,
                             typename Rebind<AccessImplementation<ImplementationT_>, ValueOtherT_, RowsV_, ColsV_>::type>;
};

namespace internal {

//! Evaluated 1x1 values of the value matrix backend of ValuesT_, with the value type ValueT_: e.g. a scalar that an operation
//! combines with values of the type ValuesT_, which is converted into values of the same backend.
template <typename ValuesT_, typename ValueT_>
using ScalarValues = typename Rebind<ValuesT_, ValueT_, 1, 1>::type;

}  // namespace internal

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Rows<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  static constexpr int value = Rows<MatrixSizeT_>::value;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Cols<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  static constexpr int value = Cols<MatrixSizeT_>::value;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct Sum<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
           ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      ValuesWrapper<typename Sum<MatrixSizeLhsT_, MatrixSizeRhsT_>::type, typename Sum<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                    typename Sum<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct Difference<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                  ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      ValuesWrapper<typename Difference<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                    typename Difference<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                    typename Difference<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Negation<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  using type = ValuesWrapper<MatrixSizeT_, ValueT_, typename Negation<AccessImplementation<ImplementationT_>>::type>;
};

// Rules to implement product:
// 1. If the LHS is a scalar (dimension == 0), revert the order and reuse the implementation where the scalar is on the RHS.
// 2. To avoid overhead, do not create temporary objects to reuse implementation, e.g. creating a 1x1 matrix from a scalar.
template <typename ValueLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
struct Product<ValueLhsT_, ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type = typename Product<ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>, ValueLhsT_>::type;
};
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
struct Product<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>, ValueRhsT_> {
  using type = ValuesWrapper<MatrixSizeLhsT_, typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Product<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::type>;
};
template <typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
struct Product<ValuesWrapper<MatrixSize<1, 1>, ValueLhsT_, ImplementationLhsT_>,
               ValuesWrapper<MatrixSize<1, 1>, ValueRhsT_, ImplementationRhsT_>> {
  // If both matrices have size 1x1, we keep the order lhs * rhs.
  using type = ValuesWrapper<typename Product<MatrixSize<1, 1>, MatrixSize<1, 1>>::type,
                             typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Product<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::type>;
};
template <typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
struct Product<ValuesWrapper<MatrixSize<1, 1>, ValueLhsT_, ImplementationLhsT_>,
               ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type = typename Product<ValueLhsT_, ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::type;
};
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
struct Product<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
               ValuesWrapper<MatrixSize<1, 1>, ValueRhsT_, ImplementationRhsT_>> {
  using type = ValuesWrapper<typename Product<MatrixSizeLhsT_, MatrixSize<1, 1>>::type,
                             typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Product<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::type>;
};
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct Product<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
               ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type = ValuesWrapper<typename Product<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                             typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Product<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct InnerProduct<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                    ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      ValuesWrapper<typename InnerProduct<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                    typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                    typename InnerProduct<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct OuterProduct<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                    ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      ValuesWrapper<typename OuterProduct<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                    typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                    typename OuterProduct<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct DotProduct<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                  ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      typename Evaluate<typename InnerProduct<typename Transpose<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>>::type,
                                              ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::type>::type;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct CrossProduct<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                    ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type =
      ValuesWrapper<typename CrossProduct<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                    typename Product<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                    typename CrossProduct<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
struct Division<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>, ValueRhsT_> {
  using type = ValuesWrapper<MatrixSizeLhsT_, typename Division<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Division<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::type>;
};
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
struct Division<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                ValuesWrapper<MatrixSize<1, 1>, ValueRhsT_, ImplementationRhsT_>> {
  using type = ValuesWrapper<typename Division<MatrixSizeLhsT_, MatrixSize<1, 1>>::type,
                             typename Division<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Division<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::type>;
};
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
struct Division<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>> {
  using type = ValuesWrapper<typename Division<MatrixSizeLhsT_, MatrixSizeRhsT_>::type,
                             typename Division<ValueType<ValueLhsT_>, ValueType<ValueRhsT_>>::type,
                             typename Division<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Transpose<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  using type =
      ValuesWrapper<typename Transpose<MatrixSizeT_>::type, ValueT_, typename Transpose<AccessImplementation<ImplementationT_>>::type>;
};

//! The type of the matrix inverse. It rejects integer matrices, whose inverse is not an integer matrix in general, before it
//! looks up the inverse of the backend, which need not exist for them (see InvertibleValueMatrixBackend): e.g. the inverses of
//! quantities and tensors compute this type for their result.
template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Inverse<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  static_assert(std::is_floating_point_v<ValueT_>,
                "The inverse of an integer matrix is not an integer matrix. Use a floating-point value type.");
  using type = ValuesWrapper<typename Inverse<MatrixSizeT_>::type, ValueT_, typename Inverse<AccessImplementation<ImplementationT_>>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct CwiseInverse<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  using type = ValuesWrapper<MatrixSizeT_, ValueT_, typename CwiseInverse<AccessImplementation<ImplementationT_>>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_, typename FunctionT_>
struct CwiseFunction<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>, FunctionT_> {
  using type = ValuesWrapper<MatrixSizeT_, ValueT_, typename CwiseFunction<AccessImplementation<ImplementationT_>, FunctionT_>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_, int BlockRowIdV_, int BlockColIdV_, int BlockRowsV_,
          int BlockColsV_>
struct Block<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_> {
  using type =
      ValuesWrapper<typename Block<MatrixSizeT_, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_>::type, ValueT_,
                    typename Block<AccessImplementation<ImplementationT_>, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_>::type>;
};

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
struct Evaluate<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>> {
  using type = ValuesWrapper<MatrixSizeT_, ValueT_, typename Evaluate<AccessImplementation<ImplementationT_>>::type>;
};

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto sum(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
         const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return typename Sum<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                      ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::
      type(internal::FromResult{}, Sum<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::value(
                                       lhs.getImplementation(), rhs.getImplementation()))
          .evaluate();
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto operator+(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
               const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return sum(lhs, rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto difference(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
                const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return typename Difference<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                             ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::
      type(internal::FromResult{}, Difference<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::value(
                                       lhs.getImplementation(), rhs.getImplementation()))
          .evaluate();
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto operator-(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
               const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return difference(lhs, rhs);
}

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
auto negation(const ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>& rhs) {
  return typename Negation<ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>>::type(
             internal::FromResult{}, Negation<AccessImplementation<ImplementationT_>>::value(rhs.getImplementation()))
      .evaluate();
}
template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
auto operator-(const ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>& rhs) {
  return negation(rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
auto product(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs, const ValueRhsT_ rhs) {
  return typename Product<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>, ValueRhsT_>::type(
             internal::FromResult{}, Product<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::value(lhs.getImplementation(), rhs))
      .evaluate();
}
template <typename ValueLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
auto product(const ValueLhsT_ lhs, const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return product(rhs, lhs);
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto product(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
             const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  using Result = typename Product<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                                  ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::type;
  // If both matrices have size 1x1, we keep the order lhs * rhs.
  if constexpr (std::is_same_v<MatrixSizeRhsT_, MatrixSize<1, 1>>) {
    return Result(internal::FromResult{},
                  Product<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::value(lhs.getImplementation(), rhs.get()))
        .evaluate();
  } else if constexpr (std::is_same_v<MatrixSizeLhsT_, MatrixSize<1, 1>>) {
    return Result(internal::FromResult{},
                  Product<AccessImplementation<ImplementationRhsT_>, ValueLhsT_>::value(rhs.getImplementation(), lhs.get()))
        .evaluate();
  } else {
    return Result(internal::FromResult{},
                  Product<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::value(
                      lhs.getImplementation(), rhs.getImplementation()))
        .evaluate();
  }
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
auto operator*(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs, const ValueRhsT_ rhs) {
  return product(lhs, rhs);
}

// Eigen::CwiseBinaryOp<Eigen::internal::scalar_product_op<int, int>,
//                     const Eigen::CwiseBinaryOp<
//                         Eigen::internal::scalar_product_op<int, int>, const Eigen::Array<int, 1, 1, 0, 1, 1>,
//                         const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<int>, const Eigen::Array<int, 1, 1, 0, 1, 1>>>,
//                     const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<int>, const Eigen::Array<int, 1, 1, 0, 1, 1>>>::
//    CwiseBinaryOp(
//        Eigen::CwiseBinaryOp<Eigen::internal::scalar_product_op<int, int>, const Eigen::Array<int, 1, 1, 0, 1, 1>,
//                             const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<int>, const Eigen::Array<int, 1, 1, 0, 1,
//                             1>>>)

// Eigen::CwiseBinaryOp<
//     Eigen::internal::scalar_product_op<double, double>,
//     const Eigen::CwiseBinaryOp<
//         Eigen::internal::scalar_sum_op<double, double>,
//         const Eigen::CwiseBinaryOp<
//             Eigen::internal::scalar_product_op<double, double>, const Eigen::Array<double, 1, 1, 0, 1, 1>,
//             const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<double>, const Eigen::Array<double, 1, 1, 0, 1, 1>>>,
//         const Eigen::CwiseBinaryOp<
//             Eigen::internal::scalar_product_op<double, double>, const Eigen::Array<double, 1, 1, 0, 1, 1>,
//             const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<double>, const Eigen::Array<double, 1, 1, 0, 1, 1>>>>,
//     const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<double>, const Eigen::Array<double, 1, 1, 0, 1, 1>>>::
//     CwiseBinaryOp(Eigen::CwiseBinaryOp<
//                   Eigen::internal::scalar_product_op<double, double>, const Eigen::Array<double, 1, 1, 0, 1, 1>,
//                   const Eigen::CwiseNullaryOp<Eigen::internal::scalar_constant_op<double>, const Eigen::Array<double, 1, 1, 0, 1,
//                   1>>>)

template <typename ValueLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_, typename ImplementationRhsT_>
auto operator*(const ValueLhsT_ lhs, const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return product(lhs, rhs);
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto operator*(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
               const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return product(lhs, rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto innerProduct(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
                  const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return lhs.innerProduct(rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto outerProduct(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
                  const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return lhs.outerProduct(rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
auto division(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs, const ValueRhsT_ rhs) {
  return typename Division<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>, ValueRhsT_>::type(
             internal::FromResult{}, Division<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::value(lhs.getImplementation(), rhs))
      .evaluate();
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto division(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
              const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  using Result = typename Division<ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>,
                                   ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>>::type;
  if constexpr (std::is_same_v<MatrixSizeRhsT_, MatrixSize<1, 1>>) {
    return Result(internal::FromResult{},
                  Division<AccessImplementation<ImplementationLhsT_>, ValueRhsT_>::value(lhs.getImplementation(), rhs.get()))
        .evaluate();
  } else {
    return Result(internal::FromResult{},
                  Division<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::value(
                      lhs.getImplementation(), rhs.getImplementation()))
        .evaluate();
  }
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename ValueRhsT_>
auto operator/(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs, const ValueRhsT_ rhs) {
  return division(lhs, rhs);
}
template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
auto operator/(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
               const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return division(lhs, rhs);
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
bool operator==(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
                const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return Comparison<AccessImplementation<ImplementationLhsT_>, AccessImplementation<ImplementationRhsT_>>::equal(lhs.getImplementation(),
                                                                                                                 rhs.getImplementation());
}

template <typename MatrixSizeLhsT_, typename ValueLhsT_, typename ImplementationLhsT_, typename MatrixSizeRhsT_, typename ValueRhsT_,
          typename ImplementationRhsT_>
bool operator!=(const ValuesWrapper<MatrixSizeLhsT_, ValueLhsT_, ImplementationLhsT_>& lhs,
                const ValuesWrapper<MatrixSizeRhsT_, ValueRhsT_, ImplementationRhsT_>& rhs) {
  return !(lhs == rhs);
}

template <typename MatrixSizeT_, typename ValueT_, typename ImplementationT_>
std::ostream& operator<<(std::ostream& lhs, const ValuesWrapper<MatrixSizeT_, ValueT_, ImplementationT_>& rhs) {
  lhs << rhs.evaluate().getImplementation();
  return lhs;
}

//! @}

}  // namespace wuzp
