#pragma once

#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "wuzp/core/Indices.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Quantity.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/trafo/PassiveLinearTransformation.hpp"
#include "wuzp/trafo/PassiveTransformation.hpp"
#include "wuzp/trafo/internal/validity.hpp"
#include "wuzp/trafo/traits.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

namespace internal {

//! The Minkowski metric eta = diag(1, -1, ..., -1) with the signature (+, -, ..., -), with the time component first, as values of
//! the type ValuesT_.
template <typename ValuesT_>
ValuesT_ minkowskiMetric() {
  auto result = identity<ValuesT_>();
  for (int index = 1; index < Rows<ValuesT_>::value; ++index) {
    result.set(index, index, typename ValuesT_::ValueT{-1});
  }
  return result;
}

}  // namespace internal

/**
 * A Lorentz transformation Lambda from the inertial frame From to the inertial frame To, which must be coordinate systems with
 * the Minkowski metric (MinkowskiCoordinateSystem, see Minkowski and SpacetimeVector): the dimensionless passive linear
 * transformation of spacetime vectors, with the time component first and in length units (x^0 = c t), that preserves the
 * Minkowski metric eta = diag(1, -1, ..., -1): Lambda^T eta Lambda = eta (Carroll, Lecture Notes on General Relativity,
 * https://arxiv.org/abs/gr-qc/9712019, eq. 1.14, whose signature (-, +, +, +) has the metric -eta, which gives the same
 * condition), e.g. a boost (see createBoostMatrix()), a spatial rotation, or their compositions. It transforms the same tensors
 * as the passive linear transformation with its matrix (see PassiveLinearTransformation). It composes with Lorentz
 * transformations into Lorentz transformations, with linear transformations into linear transformations, and with Jacobians into
 * Jacobians (see CompositionTraits). Its inverse is eta Lambda^T eta, which follows from eta = Lambda^T eta Lambda and needs no matrix
 * inverse, and with which it transforms covectors and tensors with lower indices. In debug builds, i.e. if NDEBUG is not defined, the
 * constructors check that the matrix preserves the metric (see isValid()), and throw std::invalid_argument if it does not, like those of
 * the rotations (see ActiveSpatialRotation). Release builds do not check. makeUnchecked() skips the check, e.g. in hot paths.
 */
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, MinkowskiCoordinateSystem FromT_,
          MinkowskiCoordinateSystem ToT_>
  requires AnyValueMatrix<ValuesT_>
class LorentzTransformation
    : public PassiveTransformation<LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>, FromT_, ToT_> {
 public:
  //! The passive linear transformation with the matrix of the Lorentz transformation, whose transformations it shares.
  using LinearTransformationT = PassiveLinearTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_,
                                                            typename AccessUnits<AccessImplementation<ValueT_>>::Dimensionless>;
  using ValueT = ValueT_;
  using ValuesT = typename LinearTransformationT::ValuesT;
  using UnitsT = typename LinearTransformationT::UnitsT;
  using QuantitiesT = typename LinearTransformationT::QuantitiesT;
  //! The matrix of the value matrix backend, e.g. an Eigen::Array with wuzp_eigen (see getImplementation()).
  using ImplementationT = typename QuantitiesT::ImplementationT;

  //! The identity: From and To are the same inertial frame.
  LorentzTransformation() : quantities_{internal::identity<ValuesT>()} {}

  //! The Lorentz transformation whose matrix is constructed from the arguments, e.g. its elements row by row, its quantities, or
  //! a matrix of the value matrix backend, e.g. an Eigen::Matrix4d with wuzp_eigen (see getImplementation()). Copies and moves are
  //! left to the implicit constructors, see internal::CopiesOrMoves.
  //! @throws std::invalid_argument In debug builds, if the matrix does not preserve the Minkowski metric (see isValid()).
  template <typename... Args>
    requires(sizeof...(Args) > 0 && !internal::CopiesOrMoves<LorentzTransformation, Args...>)
  explicit LorentzTransformation(Args&&... args) : quantities_{std::forward<Args>(args)...} {
    internal::checkValidity(*this, "The matrix of a Lorentz transformation must preserve the Minkowski metric: Lambda^T eta Lambda = eta.");
  }

  //! The Lorentz transformation whose matrix is constructed from the arguments, without checking it: the caller guarantees that
  //! it preserves the Minkowski metric, e.g. for a product of Lorentz transformations.
  template <typename... Args>
  static LorentzTransformation makeUnchecked(Args&&... args) {
    return LorentzTransformation{Unchecked{}, QuantitiesT{std::forward<Args>(args)...}};
  }

  //! The matrix Lambda, which transforms the components v of a spacetime vector in From into its components Lambda v in To.
  const QuantitiesT& getQuantities() const { return quantities_; }
  //! The matrix Lambda in the value matrix backend, getQuantities().getImplementation(), e.g. an Eigen::Array with wuzp_eigen, whose
  //! matrix() is an Eigen::Matrix (see ValuesWrapper::getImplementation()). The constructor takes it back.
  const ImplementationT& getImplementation() const& { return quantities_.getImplementation(); }
  //! The matrix of a temporary, e.g. of a composition, is moved out of it, so that it does not refer to the destroyed temporary.
  ImplementationT getImplementation() && { return std::move(quantities_).getImplementation(); }

  //! The inverse Lorentz transformation, from To to From, whose matrix is eta Lambda^T eta = Lambda^-1: it needs no matrix inverse.
  auto inverse() const {
    const QuantitiesT metric{internal::minkowskiMetric<ValuesT>()};
    return LorentzTransformation<DimensionV_, ValuesT_, ValueT_, ToT_, FromT_>::makeUnchecked(
        innerProduct(metric, innerProduct(quantities_.transpose(), metric)));
  }

  //! Whether the matrix preserves the Minkowski metric eta: max_ij |(Lambda^T eta Lambda - eta)_ij| <= tolerance. The
  //! constructors check it in debug builds, with the tolerance ValidityTolerance. Like the definition of Lorentz transformations
  //! (Carroll, eq. 1.14), it also accepts the improper and the non-orthochronous ones, e.g. the reflection of time, whose
  //! determinant is -1.
  bool isValid(const ValueT tolerance = ValidityTolerance<ValueT>::value()) const {
    const auto metric = internal::minkowskiMetric<ValuesT>();
    const auto& values = quantities_.getValues();
    return internal::maxAbsDifference(ValuesT{values.transpose().innerProduct(metric.innerProduct(values))}, metric) <= tolerance;
  }

  //! Whether both Lorentz transformations, which must transform between the same inertial frames, are approximately equal: their
  //! matrices are compared like the components of tensors (see Tensor::isApprox()).
  template <int DimensionOtherV_, template <typename, int, int> typename ValuesOtherT_, typename ValueOtherT_, typename FromOtherT_,
            typename ToOtherT_>
  bool isApprox(const LorentzTransformation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, FromOtherT_, ToOtherT_>& other,
                const ValueT precision = Precision<ValueT>::value()) const {
    static_assert(internal::SameFrames<LorentzTransformation, std::remove_cvref_t<decltype(other)>>::value);
    return quantities_.isApprox(other.getQuantities(), precision);
  }

 private:
  struct Unchecked {};
  LorentzTransformation(Unchecked /*tag*/, QuantitiesT quantities) : quantities_{std::move(quantities)} {}

  //! The matrix Lambda, which transforms the components v of a spacetime vector in From into its components Lambda v in To.
  QuantitiesT quantities_;
};

namespace internal {

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
struct IsChangeOfBasis<LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>> : std::true_type {};

}  // namespace internal

//! A LorentzTransformation of spacetime vectors with the time and one spatial component, (c t, x).
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using LorentzTransformation2 = LorentzTransformation<2, ValuesT_, ValueT_, FromT_, ToT_>;
//! A LorentzTransformation of spacetime vectors with the time and two spatial components, (c t, x, y).
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using LorentzTransformation3 = LorentzTransformation<3, ValuesT_, ValueT_, FromT_, ToT_>;
//! A LorentzTransformation of spacetime vectors with the time and three spatial components, (c t, x, y, z).
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using LorentzTransformation4 = LorentzTransformation<4, ValuesT_, ValueT_, FromT_, ToT_>;

// A Lorentz transformation transforms tensors like the passive linear transformation with its matrix, but with eta Lambda^T eta
// as the inverse, e.g. for covectors.
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_,
          typename ObjectT_>
struct TransformationTraits<LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>, ObjectT_>
    : TransformationTraits<typename LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>::LinearTransformationT, ObjectT_> {
};

// The composition X_AB * X_BC = X_AC of two Lorentz transformations is the Lorentz transformation Lambda_AB Lambda_BC.
template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_, typename FromRhsT_, typename ToRhsT_>
struct CompositionTraits<LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>,
                         LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>> {
  static auto compose(const LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>& lhs,
                      const LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>& rhs) {
    return LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromRhsT_, ToLhsT_>::makeUnchecked(
        innerProduct(lhs.getQuantities(), rhs.getQuantities()));
  }
};

// A Lorentz transformation is a linear transformation: its compositions with linear transformations are those of the linear
// transformation with its matrix, the products of the matrices.
template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_, typename FromRhsT_, typename ToRhsT_,
          typename... UnitsRhsT_>
struct CompositionTraits<LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>,
                         PassiveLinearTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>>
    : CompositionTraits<typename LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>::LinearTransformationT,
                        PassiveLinearTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>> {};

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename FromRhsT_, typename ToRhsT_>
struct CompositionTraits<PassiveLinearTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>,
                         LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>>
    : CompositionTraits<
          PassiveLinearTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>,
          typename LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>::LinearTransformationT> {};

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_, typename FromRhsT_, typename ToRhsT_>
bool operator==(const LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>& lhs,
                const LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>& rhs) {
  static_assert(internal::SameFrames<std::remove_cvref_t<decltype(lhs)>, std::remove_cvref_t<decltype(rhs)>>::value);
  return lhs.getQuantities() == rhs.getQuantities();
}

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_, typename FromRhsT_, typename ToRhsT_>
bool operator!=(const LorentzTransformation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_>& lhs,
                const LorentzTransformation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_>& rhs) {
  return !(lhs == rhs);
}

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
std::ostream& operator<<(std::ostream& lhs, const LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>& rhs) {
  lhs << rhs.getQuantities();
  return lhs;
}

//! The speed of light, as a quantity of the value matrix backend ValuesT_, e.g. getSpeedOfLight<wuzp_eigen::ValueMatrix, double>().
template <template <typename, int, int> typename ValuesT_, typename ValueT_>
auto getSpeedOfLight() {
  return Quantity<ValuesT_<ValueT_, 1, 1>, typename AccessUnits<AccessImplementation<ValueT_>>::Velocity>{static_cast<ValueT_>(299792458)};
}

/**
 * The Minkowski interval eta_ij v^i v^j = v_0^2 - v_1^2 - ... - v_n^2 of a vector whose first component is the time component,
 * e.g. of a spacetime vector (c t, x, y, z) or of a four-velocity, which Lorentz transformations preserve (Carroll, Lecture Notes
 * on General Relativity, https://arxiv.org/abs/gr-qc/9712019, chapter 1). It is the product with the Minkowski metric eta, so the
 * vector must be expressed in a Minkowski coordinate system (see Minkowski), in which the Euclidean dotProduct and squaredNorm
 * are rejected. All components need the same unit.
 * It takes any vector rather than SpacetimeVector, whose alias template parameters could not be deduced.
 */
template <typename QuantitiesT_, typename CoordinateSystemT_>
auto getInvariant(const Vector<QuantitiesT_, CoordinateSystemT_>& vector) {
  static_assert(internal::RejectBatch<Indices<Up>, QuantitiesT_>::value);
  static_assert(MinkowskiCoordinateSystem<CoordinateSystemT_>,
                "getInvariant() computes the interval with the Minkowski metric, so the vector must be expressed in a Minkowski "
                "coordinate system, e.g. CoordinateSystem<Spacetime, Minkowski>.");
  constexpr int dimension = Rows<QuantitiesT_>::value;
  const auto& quantities = vector.getQuantities();
  return pow<2>(quantities.template get<0, 0>()) - quantities.template block<1, 0, dimension - 1, 1>().squaredNorm();
}

/**
 * The passive Lorentz boost from From to To, in the standard form with the time component first and in length units
 * (x^0 = c t), and the signature (+, -, ..., -): x'^0 = gamma (x^0 - beta . x), with beta = v / c and the Lorentz factor
 * gamma = 1 / sqrt(1 - beta^2) (see the boost matrix B(v) in https://en.wikipedia.org/wiki/Lorentz_transformation#Proper_transformations).
 * The composition of two boosts along the same direction is the boost with the relativistic sum of their velocities, e.g. 0.5 c
 * and 0.5 c give 0.8 c; the composition of boosts along different directions also rotates (Wigner rotation).
 * From and To are Minkowski coordinate systems, like those of every LorentzTransformation.
 * The velocity follows the convention of physics, the motion of To relative to From, unlike the parameters of the passive
 * rotations, which describe their matrices, the orientation of From relative to To, in the convention of robotics (see
 * PassiveSpatialRotation).
 * @param velocity The velocity of To relative to From, i.e. of the origin of To measured in From, expressed in From: its
 * components are those of the spatial axes of From. Its magnitude, velocity.getQuantities().norm(), must be smaller than the
 * speed of light. velocity.norm() is rejected, since the velocity is expressed in From, which is a Minkowski coordinate system,
 * whose spatial part has the metric -I, so the magnitude is the norm of the components.
 * @throws std::invalid_argument If the magnitude of the velocity is not smaller than the speed of light, for which there is no
 * Lorentz boost (the Lorentz factor is infinite or not real).
 */
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_> createBoostMatrix(
    const VelocityVector<DimensionV_ - 1, ValuesT_, ValueT_, FromT_>& velocity) {
  using QuantitiesT = typename LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>::QuantitiesT;
  using QuantityT = Quantity<ValuesT_<ValueT_, 1, 1>, typename AccessUnits<AccessImplementation<ValueT_>>::Dimensionless>;
  // The velocity is expressed in From, a Minkowski coordinate system, in which squaredNorm() of a vector is rejected. The spatial
  // part of the Minkowski metric is -I, so the squared magnitude of the velocity is the squared norm of its components.
  const QuantityT squaredBeta{velocity.getQuantities().squaredNorm() / pow<2>(getSpeedOfLight<ValuesT_, ValueT_>())};
  // Also rejects NaN.
  if (!(squaredBeta.getValue() < 1)) {
    throw std::invalid_argument("The magnitude of the velocity of a Lorentz boost must be smaller than the speed of light.");
  }
  const auto lorentzFactor{pow<-1, 2>(QuantityT{ValueT_{1}} - squaredBeta)};
  // The spatial part uses (lorentzFactor - 1) / |v|^2 = lorentzFactor^2 / ((lorentzFactor + 1) c^2). The right-hand side is
  // finite for v = 0, where the left-hand side divides zero by zero, and numerically more stable for small velocities.
  const auto spatialFactor{pow<2>(lorentzFactor) /
                           ((lorentzFactor + QuantityT{ValueT_{1}}) * pow<2>(getSpeedOfLight<ValuesT_, ValueT_>()))};
  QuantitiesT quantities;
  // Set the lower left matrix inclusive the diagonal.
  for (int row = 0; row < DimensionV_; ++row) {
    for (int col = 0; col < row + 1; ++col) {
      QuantityT quantity;
      // For row 0, the column is 0 too.
      if (row == 0) {
        quantity = lorentzFactor;
      } else if (col == 0) {
        quantity = -lorentzFactor / getSpeedOfLight<ValuesT_, ValueT_>() * velocity.getQuantities().get(row - 1, 0);
      } else if (col == row) {
        quantity = QuantityT{ValueT_{1}} + spatialFactor * pow<2>(velocity.getQuantities().get(row - 1, 0));
      } else {
        quantity = spatialFactor * velocity.getQuantities().get(col - 1, 0) * velocity.getQuantities().get(row - 1, 0);
      }
      quantities.set(row, col, quantity);
    }
  }
  // Upper right matrix is mirrored.
  for (int row = 0; row < DimensionV_; ++row) {
    for (int col = row + 1; col < DimensionV_; ++col) {
      quantities.set(row, col, quantities.get(col, row));
    }
  }
  // The boost preserves the metric by construction: it is not checked, which would fail for Lorentz factors so large that the
  // rounding errors of gamma^2 exceed the tolerance.
  return LorentzTransformation<DimensionV_, ValuesT_, ValueT_, FromT_, ToT_>::makeUnchecked(std::move(quantities));
}

//! @}

}  // namespace wuzp
