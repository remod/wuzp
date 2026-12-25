#pragma once

#include <ostream>
#include <type_traits>
#include <utility>

#include "wuzp/core/Indices.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/trafo/PassiveTransformation.hpp"
#include "wuzp/trafo/internal/apply_units.hpp"
#include "wuzp/trafo/internal/pull_back.hpp"
#include "wuzp/trafo/internal/push_forward.hpp"
#include "wuzp/trafo/internal/with_quantities.hpp"
#include "wuzp/trafo/traits.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, AnyCoordinateSystem FromT_,
          AnyCoordinateSystem ToT_, typename... UnitsT_>
  requires AnyValueMatrix<ValuesT_>
class PassiveLinearTransformation;

namespace internal {

//! The passive linear transformation from FromT_ to ToT_ whose square matrix has the quantities QuantitiesT_, e.g. the product or
//! the inverse of the matrices of linear transformations, with the units given like the aliases give them (see ApplyUnits), so
//! that e.g. the product of two dimensionless linear transformations has a single dimensionless unit.
template <template <typename, int, int> typename ValuesT_, typename FromT_, typename ToT_, typename QuantitiesT_>
struct PassiveLinearTransformationOf {
  template <typename... UnitsT_>
  using WithUnits =
      PassiveLinearTransformation<Rows<QuantitiesT_>::value, ValuesT_, typename QuantitiesT_::ValueT, FromT_, ToT_, UnitsT_...>;
  using type = typename ApplyUnits<typename QuantitiesT_::UnitsT, WithUnits>::type;
};

template <template <typename, int, int> typename ValuesT_, typename FromT_, typename ToT_, typename QuantitiesT_>
auto makePassiveLinearTransformation(QuantitiesT_ quantities) {
  return typename PassiveLinearTransformationOf<ValuesT_, FromT_, ToT_, QuantitiesT_>::type{std::move(quantities)};
}

}  // namespace internal

/**
 * A passive linear transformation, i.e. a change of basis, from the coordinate system From to the coordinate system To of the
 * same dimension, like a rotation, whose square matrix A transforms the components v of a vector in From into its components A v
 * in To. The objects it transforms must be expressed in From. Rotations and Lorentz transformations are passive linear transformations, as
 * classes of their own, which check their validity and invert without a matrix inverse (see PassiveSpatialRotation and
 * LorentzTransformation). A change of basis is the Jacobian of the identity map from From to To, so it composes with Jacobians
 * into Jacobians, by the chain rule. A linear map between coordinate systems of different dimensions is not a change of basis:
 * it is the Jacobian of a change of coordinates, which maps the tangent objects, not the points, and pulls covectors back rather
 * than transforming them with an inverse (see Jacobian).
 * The rows of A are the dual basis covectors of To, and the basis vectors of To are the columns of A^-1, all expressed in From:
 * the dual basis covectors transform like the components, and the basis vectors with the inverse (Carroll, Lecture Notes on
 * General Relativity, https://arxiv.org/abs/gr-qc/9712019, eqs. 1.38 and 1.30). Only if both bases are orthonormal, e.g. for a
 * rotation, whose inverse is its transpose, are the rows of A also the basis vectors of To.
 */
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, AnyCoordinateSystem FromT_,
          AnyCoordinateSystem ToT_, typename... UnitsT_>
  requires AnyValueMatrix<ValuesT_>
class PassiveLinearTransformation
    : public PassiveTransformation<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>, FromT_, ToT_> {
 public:
  using ValueT = ValueT_;
  using ValuesT = ValuesT_<ValueT_, DimensionV_, DimensionV_>;
  using UnitsT = TypeMatrix<DimensionV_, DimensionV_, UnitsT_...>;
  using QuantitiesT = Quantities<ValuesT, UnitsT>;
  //! The matrix of the value matrix backend, e.g. an Eigen::Array with wuzp_eigen (see getImplementation()).
  using ImplementationT = typename QuantitiesT::ImplementationT;

  //! The linear transformation whose matrix A is constructed from the arguments, e.g. its elements row by row, its quantities or
  //! a matrix of the value matrix backend, e.g. an Eigen::Matrix with wuzp_eigen (see getImplementation()). Copies and moves are
  //! left to the implicit constructors, see internal::CopiesOrMoves.
  template <typename... Args>
    requires(!internal::CopiesOrMoves<PassiveLinearTransformation, Args...>)
  explicit PassiveLinearTransformation(Args&&... args) : quantities_{std::forward<Args>(args)...} {}

  //! The matrix A, which transforms the components v of a vector in From into its components A v in To. It maps one coordinate
  //! system into another, so it is not a tensor in one coordinate system, and there is no getTensor(), unlike for active linear
  //! transformations.
  const QuantitiesT& getQuantities() const { return quantities_; }
  //! The matrix A in the value matrix backend, getQuantities().getImplementation(), e.g. an Eigen::Array with wuzp_eigen, whose
  //! matrix() is an Eigen::Matrix (see ValuesWrapper::getImplementation()). The constructor takes it back.
  const ImplementationT& getImplementation() const& { return quantities_.getImplementation(); }
  //! The matrix of a temporary, e.g. of a composition, is moved out of it, so that it does not refer to the destroyed temporary.
  ImplementationT getImplementation() && { return std::move(quantities_).getImplementation(); }

  /**
   * The inverse transformation, from To to From, whose matrix is the matrix inverse A^-1 (see Quantities::inverse()): its units
   * must describe a linear map. This needs a value matrix backend with matrix inverses
   * (InvertibleValueMatrixBackend). The inverses of rotations and Lorentz transformations need no matrix inverse (see
   * PassiveSpatialRotation::inverse() and LorentzTransformation::inverse()).
   */
  auto inverse() const { return internal::makePassiveLinearTransformation<ValuesT_, ToT_, FromT_>(quantities_.inverse()); }

  //! Whether both linear transformations, which must transform between the same coordinate systems, are approximately equal:
  //! their matrices are compared like the components of tensors (see Tensor::isApprox()).
  template <int DimensionOtherV_, template <typename, int, int> typename ValuesOtherT_, typename ValueOtherT_, typename FromOtherT_,
            typename ToOtherT_, typename... UnitsOtherT_>
  bool isApprox(
      const PassiveLinearTransformation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, FromOtherT_, ToOtherT_, UnitsOtherT_...>& other,
      const ValueT precision = Precision<ValueT>::value()) const {
    static_assert(internal::SameFrames<PassiveLinearTransformation, std::remove_cvref_t<decltype(other)>>::value);
    return quantities_.isApprox(other.getQuantities(), precision);
  }

 private:
  //! The matrix A, which transforms the components v of a vector in From into its components A v in To. It is multiplied with
  //! the quantities of the tensors it transforms (see internal::withQuantities()).
  QuantitiesT quantities_;
};

namespace internal {

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename NewFromT_, typename NewToT_>
struct WithFrames<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>, NewFromT_, NewToT_> {
  using type = PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, NewFromT_, NewToT_, UnitsT_...>;
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_>
struct IsChangeOfBasis<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>> : std::true_type {};

}  // namespace internal

// The tensors are expressed in From (see PassiveTransformation::transform()). Their components are transformed, and the result
// is expressed in To.
// The transformations of tensors by a passive linear transformation, and its compositions, only use its matrix, getQuantities(),
// and the matrix of its inverse, inverse().getQuantities(): they take any transformation with the matrix of the linear
// transformation, so that those of the rotations and of the Lorentz transformations, which are linear transformations too,
// inherit them (see PassiveSpatialRotation and LorentzTransformation). Their inverses, R^T and eta Lambda^T eta, need no matrix
// inverse, so they transform covectors and tensors with lower indices without its rounding errors, and also for integer
// matrices.

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_>
struct TransformationTraits<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>,
                            Tensor<Indices<Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>> {
  template <typename TransformationT_>
  static auto transform(const TransformationT_& transformation,
                        const Tensor<Indices<Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>& object) {
    // A covector transforms with the inverse, w' = w A^-1: it is pulled back by A^-1, which maps the vectors of To into From.
    return internal::pullBack<ToT_, FromT_>(transformation.inverse().getQuantities(), object);
  }
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_>
struct TransformationTraits<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>,
                            Tensor<Indices<Down, Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>> {
  template <typename TransformationT_>
  static auto transform(const TransformationT_& transformation,
                        const Tensor<Indices<Down, Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>& object) {
    // A tensor with two lower indices, e.g. a mass matrix, transforms like M' = A^-T M A^-1: it is pulled back by A^-1.
    return internal::pullBack<ToT_, FromT_>(transformation.inverse().getQuantities(), object);
  }
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_, typename AbsoluteOtherT_>
struct TransformationTraits<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>,
                            Tensor<Indices<Up>, QuantitiesOtherT_, CoordinateSystemOtherT_, AbsoluteOtherT_>> {
  template <typename TransformationT_>
  static auto transform(const TransformationT_& transformation,
                        const Tensor<Indices<Up>, QuantitiesOtherT_, CoordinateSystemOtherT_, AbsoluteOtherT_>& object) {
    // A vector transforms like v' = A v, also a point, through its coordinates relative to the origin.
    return internal::pushForward<FromT_, ToT_>(transformation.getQuantities(), object);
  }
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_>
struct TransformationTraits<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>,
                            Tensor<Indices<Up, Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>> {
  template <typename TransformationT_>
  static auto transform(const TransformationT_& transformation,
                        const Tensor<Indices<Up, Down>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>& object) {
    // A linear map transforms like T' = A T A^-1.
    return internal::withQuantities<FromT_, ToT_>(
        object,
        innerProduct(transformation.getQuantities(), innerProduct(object.getQuantities(), transformation.inverse().getQuantities())));
  }
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_>
struct TransformationTraits<PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>,
                            Tensor<Indices<Up, Up>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>> {
  template <typename TransformationT_>
  static auto transform(const TransformationT_& transformation,
                        const Tensor<Indices<Up, Up>, QuantitiesOtherT_, CoordinateSystemOtherT_, Relative>& object) {
    // A tensor with two upper indices, e.g. a covariance matrix, transforms like T' = A T A^T.
    return internal::pushForward<FromT_, ToT_>(transformation.getQuantities(), object);
  }
};

// The composition X_AB * X_BC = X_AC of two linear transformations is the product of their matrices, A_lhs A_rhs.
template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename FromRhsT_, typename ToRhsT_, typename... UnitsRhsT_>
struct CompositionTraits<PassiveLinearTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>,
                         PassiveLinearTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>> {
  template <typename LhsT_, typename RhsT_>
  static auto compose(const LhsT_& lhs, const RhsT_& rhs) {
    return internal::makePassiveLinearTransformation<ValuesLhsT_, FromRhsT_, ToLhsT_>(
        innerProduct(lhs.getQuantities(), rhs.getQuantities()));
  }
};

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename FromRhsT_, typename ToRhsT_, typename... UnitsRhsT_>
bool operator==(const PassiveLinearTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>& lhs,
                const PassiveLinearTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>& rhs) {
  static_assert(internal::SameFrames<std::remove_cvref_t<decltype(lhs)>, std::remove_cvref_t<decltype(rhs)>>::value);
  return lhs.getQuantities() == rhs.getQuantities();
}

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename FromRhsT_, typename ToRhsT_, typename... UnitsRhsT_>
bool operator!=(const PassiveLinearTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>& lhs,
                const PassiveLinearTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>& rhs) {
  return !(lhs == rhs);
}

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename... UnitsT_>
std::ostream& operator<<(std::ostream& lhs,
                         const PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_, UnitsT_...>& rhs) {
  lhs << rhs.getQuantities();
  return lhs;
}

//! @}

}  // namespace wuzp
