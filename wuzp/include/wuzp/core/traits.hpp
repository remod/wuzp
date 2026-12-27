#pragma once

#include <type_traits>
#include <utility>

#include "wuzp/core/helpers.hpp"

namespace wuzp {

//! \addtogroup backend_interface
//! @{

// Some operations (sums, differences, products, divisions) require the corresponding trait to be defined for an arbitrary number of
// arguments.
#define WUZP_DEFINE_RECURSIVE_TRAIT_IMPL(Name, NameStr)                                                                       \
  template <typename... Ts>                                                                                                   \
  struct Name;                                                                                                                \
  template <typename T0>                                                                                                      \
  struct Name<T0> {                                                                                                           \
    using type = T0;                                                                                                          \
  };                                                                                                                          \
  template <typename T0, typename T1>                                                                                         \
  struct Name<T0, T1> {                                                                                                       \
    /* NOLINTNEXTLINE(bugprone-macro-parentheses) */                                                                          \
    static_assert(internal::FailOnInstantiation<Name<T0, T1>>::value, "'" NameStr "' trait not specialized for given type."); \
  };                                                                                                                          \
  template <typename T0, typename T1, typename T2, typename... Ts>                                                            \
  struct Name<T0, T1, T2, Ts...> {                                                                                            \
    /* NOLINTNEXTLINE(bugprone-macro-parentheses) */                                                                          \
    using type = typename Name<typename Name<T0, T1>::type, T2, Ts...>::type;                                                 \
  };
#define WUZP_DEFINE_RECURSIVE_TRAIT(Name) WUZP_DEFINE_RECURSIVE_TRAIT_IMPL(Name, #Name)

namespace internal {

template <typename Label>
struct Tag {};
template <typename T, typename... Args>
struct GetTag;

struct FromSimilarLabel {};
using FromSimilar = Tag<FromSimilarLabel>;
struct FromImplementationLabel {};
using FromImplementation = Tag<FromImplementationLabel>;
struct FromImplementationArgsLabel {};
using FromImplementationArgs = Tag<FromImplementationArgsLabel>;

//! The tag of the values of the result of a trait of a value matrix backend, e.g. of Sum<AccessImplementation<...>>::value(),
//! which the operations of the core move into their results: the results of the traits do not share the values of their operands
//! (see "Results of operations are evaluated" in DESIGN.md), unlike a matrix that a caller passes to the constructor of the values,
//! e.g. a view of a Blitz++ array, which the constructor copies with Copy (see ValuesWrapper). It is internal: only the operations
//! of the core construct values with it.
struct FromResultLabel {};
using FromResult = Tag<FromResultLabel>;

}  // namespace internal

//! The types of a type matrix, row by row, as a std::tuple in `type`.
template <typename T>
struct GetTypes {
  static_assert(internal::FailOnInstantiation<GetTypes<T>>::value, "'GetTypes' trait not specialized for given type.");
};

//! The single type of a homogeneous matrix, in `type`: e.g. the type of a type matrix whose elements have the same type, or the
//! quantity of quantities whose elements have the same unit.
template <typename T>
struct GetType {
  static_assert(internal::FailOnInstantiation<GetType<T>>::value, "'GetType' trait not specialized for given type.");
};

//! The value type of values, in `type`, e.g. double for wuzp_eigen::ValueMatrixD<3, 1>.
template <typename T>
struct GetValue {
  static_assert(internal::FailOnInstantiation<GetValue<T>>::value, "'GetValue' trait not specialized for given type.");
};

//! The number of rows of a matrix, e.g. of values, of units, of quantities or of the components of a tensor, in `value`.
template <typename T>
struct Rows {
  static_assert(internal::FailOnInstantiation<Rows<T>>::value, "'Rows' trait not specialized for given type.");
};

//! The number of columns of a matrix, like Rows, in `value`.
template <typename T>
struct Cols {
  static_assert(internal::FailOnInstantiation<Cols<T>>::value, "'Cols' trait not specialized for given type.");
};

//! The number of the sizes of a matrix that are larger than 1, in `value`: 0 for a scalar, 1 for a vector or a covector, and 2
//! for a matrix.
template <typename T>
struct Dimension {
  static constexpr int value = static_cast<int>(Rows<T>::value > 1) + static_cast<int>(Cols<T>::value > 1);
};

//! The comparison of two matrices of a value matrix backend: `equal(lhs, rhs)` whether they are equal, and
//! `approxEqual(lhs, rhs, precision)` whether they are equal up to the relative precision (see ValuesWrapper::isApprox()).
template <typename Lhs, typename Rhs>
struct Comparison {
  static_assert(internal::FailOnInstantiation<Comparison<Lhs, Rhs>>::value, "'Comparison' trait not specialized for given type.");
};

//! The sum is performed elementwise.
WUZP_DEFINE_RECURSIVE_TRAIT(Sum)
template <typename Lhs, typename Rhs>
struct Sum<ValueType<Lhs>, ValueType<Rhs>> {
  static_assert(std::is_same<Lhs, Rhs>::value, "Value types mismatch.");
  using type = Lhs;
};
//! \cond
template <typename Lhs, typename Rhs>
auto sum(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The difference is performed elementwise.
WUZP_DEFINE_RECURSIVE_TRAIT(Difference)
template <typename Lhs, typename Rhs>
struct Difference<ValueType<Lhs>, ValueType<Rhs>> {
  static_assert(std::is_same<Lhs, Rhs>::value, "Value types mismatch.");
  using type = Lhs;
};
// Using `auto` as return type results in compiler error: function is used before deduction of `auto`.
//! \cond
template <typename Lhs, typename Rhs>
auto difference(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The negation is performed elementwise.
template <typename Rhs>
struct Negation {
  static_assert(internal::FailOnInstantiation<Negation<Rhs>>::value, "'Negation' trait not specialized for given type.");
};
//! \cond
template <typename Rhs>
auto negation(const Rhs& rhs);
//! \endcond

//! The product is performed elementwise.
WUZP_DEFINE_RECURSIVE_TRAIT(Product)
template <typename Lhs, typename Rhs>
struct Product<ValueType<Lhs>, ValueType<Rhs>> {
  static_assert(std::is_same<Lhs, Rhs>::value, "Value types mismatch.");
  using type = Lhs;
};
//! \cond
template <typename Lhs, typename Rhs>
auto product(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The matrix product, e.g. of a matrix and a vector, or of a covector and a vector.
WUZP_DEFINE_RECURSIVE_TRAIT(InnerProduct)
//! \cond
template <typename Lhs, typename Rhs>
auto innerProduct(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The outer product of a column and a row, a matrix, e.g. of a vector and a covector.
WUZP_DEFINE_RECURSIVE_TRAIT(OuterProduct)
//! \cond
template <typename Lhs, typename Rhs>
auto outerProduct(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The dot product of two vectors of the same size, sum_i v_i w_i.
template <typename Lhs, typename Rhs>
struct DotProduct {
  static_assert(internal::FailOnInstantiation<DotProduct<Lhs, Rhs>>::value, "'DotProduct' trait not specialized for given type.");
};
//! \cond
template <typename Lhs, typename Rhs>
auto dotProduct(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The cross product of two three-dimensional vectors.
template <typename Lhs, typename Rhs>
struct CrossProduct {
  static_assert(internal::FailOnInstantiation<CrossProduct<Lhs, Rhs>>::value, "'CrossProduct' trait not specialized for given type.");
};
//! \cond
template <typename Lhs, typename Rhs>
auto crossProduct(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The division is performed elementwise.
WUZP_DEFINE_RECURSIVE_TRAIT(Division)
template <typename Lhs, typename Rhs>
struct Division<ValueType<Lhs>, ValueType<Rhs>> {
  static_assert(std::is_same<Lhs, Rhs>::value, "Value types mismatch.");
  using type = Lhs;
};
//! \cond
template <typename Lhs, typename Rhs>
auto division(const Lhs& lhs, const Rhs& rhs);
//! \endcond

//! The power with the exponent ExponentT_, a Rational: of a unit, or elementwise of a matrix, in `type`.
template <typename T, typename ExponentT_>
struct Power {
  static_assert(internal::FailOnInstantiation<Power<T, ExponentT_>>::value, "'Power' trait not specialized for given type.");
};

//! The transpose of a matrix.
template <typename T>
struct Transpose {
  static_assert(internal::FailOnInstantiation<Transpose<T>>::value, "'Transpose' trait not specialized for given type.");
};

//! The element in the row ElementRowIdV_ and the column ElementColIdV_ of a matrix of types, e.g. of units, in `type`.
template <typename Object, int ElementRowIdV_, int ElementColIdV_>
struct Element {
  static_assert(internal::FailOnInstantiation<Element<Object, ElementRowIdV_, ElementColIdV_>>::value,
                "'Element' trait not specialized for given type.");
};

//! The block of a matrix of BlockRowsV_ rows and BlockColsV_ columns from the row BlockRowIdV_ and the column BlockColIdV_, like
//! Eigen's block().
template <typename Object, int BlockRowIdV_, int BlockColIdV_, int BlockRowsV_, int BlockColsV_>
struct Block {
  static_assert(internal::FailOnInstantiation<Block<Object, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_>>::value,
                "'Block' trait not specialized for given type.");
};

//! The Euclidean norm of a vector.
template <typename T>
struct Norm {
  static_assert(internal::FailOnInstantiation<Norm<T>>::value, "'Norm' trait not specialized for given type.");
};

//! The squared Euclidean norm of a vector.
template <typename T>
struct SquaredNorm {
  static_assert(internal::FailOnInstantiation<SquaredNorm<T>>::value, "'SquaredNorm' trait not specialized for given type.");
};

//! The determinant of a square matrix.
template <typename T>
struct Determinant {
  static_assert(internal::FailOnInstantiation<Determinant<T>>::value, "'Determinant' trait not specialized for given type.");
};

//! The inverse: the matrix inverse of a matrix, like Eigen's MatrixBase::inverse(), and the reciprocal of a single unit or number.
template <typename T>
struct Inverse {
  static_assert(internal::FailOnInstantiation<Inverse<T>>::value, "'Inverse' trait not specialized for given type.");
};

//! The elementwise reciprocal of a matrix, like Eigen's ArrayBase::inverse() or cwiseInverse().
template <typename T>
struct CwiseInverse {
  static_assert(internal::FailOnInstantiation<CwiseInverse<T>>::value, "'CwiseInverse' trait not specialized for given type.");
};

//! A function applied to every element of a matrix, like Eigen's DenseBase::unaryExpr(): `value(impl, function)` returns the
//! matrix of the results. FunctionT_ is a function object, e.g. a lambda, that maps a value of the value type to a value of the
//! value type, so the result has the value type and the size of the matrix. The elementwise functions of quantities, e.g.
//! pow<1, 2>() of a matrix, compute their values with it, so that they compute the same with every value matrix backend.
template <typename T, typename FunctionT_>
struct CwiseFunction {
  static_assert(internal::FailOnInstantiation<CwiseFunction<T, FunctionT_>>::value,
                "'CwiseFunction' trait not specialized for given type.");
};

//! The identity of the multiplication, in `type`: the dimensionless unit for a unit, and 1 for a Rational.
template <typename T>
struct Identity {
  static_assert(internal::FailOnInstantiation<Identity<T>>::value, "'Identity' trait not specialized for given type.");
};

//! Sets a matrix of a value matrix backend to zero: `run(impl)`.
template <typename T>
struct Zero {
  static_assert(internal::FailOnInstantiation<Zero<T>>::value, "'Zero' trait not specialized for given type.");
};

//! Sets a floating point matrix of a value matrix backend to random values: `run(impl)`.
template <typename T>
struct Random {
  static_assert(internal::FailOnInstantiation<Random<T>>::value, "'Random' trait not specialized for given type.");
};

//! The evaluated type of T, in `type`, e.g. the matrix of a lazy expression of a value matrix backend, which specializes it for
//! AccessImplementation of its matrices and expressions, where `value(impl)` returns the evaluated matrix.
template <typename T>
struct Evaluate {
  using type = std::decay_t<T>;  // Default e.g. for arithmetic types.
};

// A value matrix backend adapts a linear algebra library by specializing the traits of this file, e.g. Sum, Transpose or Copy,
// for AccessImplementation<ImplementationT_>, where ImplementationT_ is a matrix or an expression of the library. ValueMatrixBackend
// in concepts.hpp lists the traits the core needs. The specializations are constrained to the backend's own implementation types,
// e.g. `template <EigenArray ImplementationT_>`, so that several value matrix backends can be used in one program (see "The backend
// interface" in DESIGN.md). Specializations that apply a C++ operator of the library, e.g. `implLhs + implRhs` for Sum, inherit
// it from internal/operator_traits.hpp, e.g. from internal::OperatorSum.

// Value matrices, quantities and tensors have value semantics with every backend: they never share their values with another
// object (see "Results of operations are evaluated" in DESIGN.md). A value matrix backend provides this with Copy and Move,
// which it specializes for AccessImplementation<ImplementationT_> of all its implementation types, including expressions. The
// results of its other traits, e.g. Transpose<AccessImplementation<ImplementationT_>>::value() or Evaluate, may be lazy
// expressions, which the core evaluates into new matrices, but must not be matrices that share the values of their operands:
// the core moves such results instead of copying them. E.g. Blitz++'s transpose() and slices are arrays that share the values
// of the original, so the Blitz++ backend copies them.

//! Copies a matrix of a value matrix backend: `value` returns the copy, which must not share its values with the original.
//! Eigen copies with the copy constructor; Blitz++, whose copy constructor shares the values, makes a deep copy. A copy of an
//! expression may refer to the same operands, like the expression itself.
template <typename T>
struct Copy {
  static_assert(internal::FailOnInstantiation<Copy<T>>::value, "'Copy' trait not specialized for given type.");
};

//! Moves a matrix of a value matrix backend: `construct` returns the moved matrix, `assign` moves it into another one. The
//! moved-from matrix may be left empty, like a moved-from dynamic Eigen matrix, so it can only be assigned to or destroyed.
//! Eigen moves with its move constructor and assignment; Blitz++, which cannot move arrays, hands the values over and leaves the
//! moved-from array empty, so that no two arrays share them.
template <typename T>
struct Move {
  static_assert(internal::FailOnInstantiation<Move<T>>::value, "'Move' trait not specialized for given type.");
};

//! Whether an object is absolute, i.e. a point, in `value`.
template <typename T>
struct IsAbsolute {
  static_assert(internal::FailOnInstantiation<IsAbsolute<T>>::value, "'IsAbsolute' trait not specialized for given type.");
};

//! The relative object with the components of an absolute one: `make(object)` returns it (see makeRelative()).
template <typename T>
struct MakeRelative {
  static_assert(internal::FailOnInstantiation<MakeRelative<T>>::value, "'MakeRelative' trait not specialized for given type.");
};
//! The vector from the origin of the coordinate system to a point, p - o: the same components, as a relative object.
//! \ingroup points_vectors_and_tensors
template <typename T>
auto makeRelative(T t) {
  return MakeRelative<T>::make(std::move(t));
}

//! The absolute object with the components of a relative one: `make(object)` returns it (see makeAbsolute()).
template <typename T>
struct MakeAbsolute {
  static_assert(internal::FailOnInstantiation<MakeAbsolute<T>>::value, "'MakeAbsolute' trait not specialized for given type.");
};
//! The point at a vector from the origin of the coordinate system, o + v: the same components, as an absolute object.
//! \ingroup points_vectors_and_tensors
template <typename T>
auto makeAbsolute(T t) {
  return MakeAbsolute<T>::make(std::move(t));
}

//! The coordinate system of an object, e.g. of a tensor, of an active transformation or of a spatial vector, in `type`.
template <typename T>
struct GetCoordinateSystem {
  static_assert(internal::FailOnInstantiation<GetCoordinateSystem<T>>::value,
                "'GetCoordinateSystem' trait not specialized for given type.");
};

//! The type of an object with its values in the coordinate system NewCoordinateSystemT_, in `type` (see castCoordinateSystem()).
template <typename T, typename NewCoordinateSystemT_>
struct CastCoordinateSystem {
  static_assert(internal::FailOnInstantiation<CastCoordinateSystem<T, NewCoordinateSystemT_>>::value,
                "'CastCoordinateSystem' trait not specialized for given types.");
};
//! The object t with the same values in the coordinate system To: nothing is transformed, e.g. for a coordinate system that is
//! known to coincide with To.
//! \ingroup coordinate_systems
template <typename To, typename T>
auto castCoordinateSystem(T t) {
  return typename Evaluate<typename CastCoordinateSystem<T, To>::type>::type{std::move(t).getValues()};
}

//! Allocates a default constructed matrix of a value matrix backend for the size MatrixSizeT_: `run(impl)`, e.g. nothing for the
//! fixed-size arrays of Eigen, and resize() for Blitz++.
template <typename ImplementationT_, typename MatrixSizeT_>
struct ReserveMemory;

//! Whether a matrix of a value matrix backend has the size MatrixSizeT_: `value(impl)`. The core checks a matrix that a caller passes
//! with it. A backend only specializes it if its matrices know their size only at run time, e.g. Blitz++: a size that is part of
//! the type of the matrix, e.g. of the fixed-size arrays of Eigen, always matches.
template <typename T, typename MatrixSizeT_>
struct HasMatrixSize;
template <typename ImplementationT_, typename MatrixSizeT_>
struct HasMatrixSize<AccessImplementation<ImplementationT_>, MatrixSizeT_> {
  static constexpr bool value(const ImplementationT_& /*impl*/) { return true; }
};

//! Initializes an allocated matrix of a value matrix backend with its elements, row by row: `run(impl, values...)`, where
//! ArgsTupleT_ is the std::tuple of their types. The core converts the elements into the value type first, so ArgsTupleT_ is
//! always a std::tuple that repeats the value type once per element of the matrix, e.g. std::tuple<double, double> for two elements.
template <typename ImplementationT_, typename ArgsTupleT_>
struct Initialize;

//! Element access of a matrix of a value matrix backend: `get(impl, row, col)` returns an element, `set(impl, row, col, value)`
//! sets it. Eigen and Blitz++ both access elements with `impl(row, col)`.
template <typename T>
struct Coefficient {
  static_assert(internal::FailOnInstantiation<Coefficient<T>>::value, "'Coefficient' trait not specialized for given type.");
};

//! The evaluated type of another value type and size, of the same backend as T: e.g. the 1x1 values of a scalar that an
//! operation combines with values of the type T. A value matrix backend specializes it for
//! AccessImplementation<ImplementationT_>, where `type` is the matrix of its ValueMatrix<ValueT_, RowsV_, ColsV_>, so that
//! the core never needs a default value matrix backend and several backends can be used in one program.
template <typename T, typename ValueT_, int RowsV_, int ColsV_>
struct Rebind {
  static_assert(internal::FailOnInstantiation<Rebind<T, ValueT_, RowsV_, ColsV_>>::value, "'Rebind' trait not specialized for given type.");
};

//! The units for values of the arithmetic type ValueT_, e.g. double, specialized for AccessImplementation<ValueT_> by the units
//! backend, e.g. `Length` and `Force` (see UnitSystem in concepts.hpp). A program uses exactly one units backend: the
//! specializations of the backends are the same template for every value type, so two of them cannot be used together.
template <typename UnitT_>
struct AccessUnits {
  static_assert(internal::FailOnInstantiation<AccessUnits<UnitT_>>::value,
                "'AccessUnits' trait not specialized for given type. Make sure you included the necessary unit headers.");
};

//! @}

/**
 * The default precision of isApprox() for values of the type ValueT_, which compares relatively: 1e-12 for double and 1e-5 for
 * float. Integers compare exactly, so their precision is 0, and long double has the precision of double, whose representation it
 * shares with MSVC. Every arithmetic type, the value types of value matrices (see ArithmeticValue in concepts.hpp), has one, since MSVC
 * instantiates the default arguments of isApprox() together with its class, e.g. the values, also where isApprox() is not called.
 * The standard only instantiates them where a call uses them (https://eel.is/c++draft/temp.inst#12), as GCC and Clang do.
 * The primary template is the case of the integers, which rejects the other types, rather than a partial specialization
 * `requires std::is_integral_v<ValueT_> struct Precision<ValueT_>`, which differs from the primary template only by its
 * constraint, so that the precisions that MSVC needs for every arithmetic type do not rely on its support of such specializations.
 * \ingroup value_matrices
 */
template <typename ValueT_>
struct Precision {
  static_assert(std::is_integral_v<ValueT_>, "'Precision' trait not specialized for given types.");
  static constexpr ValueT_ value() { return 0; }
};

template <>
struct Precision<float> {
  static constexpr float value() { return 1e-5f; }
};

template <>
struct Precision<double> {
  static constexpr double value() { return 1e-12; }
};

template <>
struct Precision<long double> {
  static constexpr long double value() { return Precision<double>::value(); }
};

}  // namespace wuzp

// The macros only define the recursive traits of this header, and are not part of the API.
#undef WUZP_DEFINE_RECURSIVE_TRAIT
#undef WUZP_DEFINE_RECURSIVE_TRAIT_IMPL
