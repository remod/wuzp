#pragma once

#include <type_traits>
#include <utility>

#include "wuzp/core/concepts.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/trafo/PassiveTransformation.hpp"
#include "wuzp/trafo/PassiveTranslation.hpp"
#include "wuzp/trafo/internal/intermediate_coordinate_system.hpp"
#include "wuzp/trafo/internal/rigid.hpp"
#include "wuzp/trafo/traits.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

template <EuclideanCoordinateSystem FromT_, EuclideanCoordinateSystem ToT_, AnyRotation RotationT_, typename TranslationT_>
class PassiveProperRigidTransformationTemplate;

namespace internal {

//! The proper rigid transformation from NewFromT_ to NewToT_ whose rotation and translation are of the kinds of RotationT_ and
//! TranslationT_, e.g. the result of a composition: the rotation transforms from NewFromT_ to the intermediate coordinate system,
//! the translation from there to NewToT_.
template <typename RotationT_, typename TranslationT_, typename NewFromT_, typename NewToT_>
using PassiveRigidOf =
    PassiveProperRigidTransformationTemplate<NewFromT_, NewToT_,
                                             typename WithFrames<RotationT_, NewFromT_, Intermediate<NewFromT_, NewToT_>>::type,
                                             typename WithFrames<TranslationT_, Intermediate<NewFromT_, NewToT_>, NewToT_>::type>;

//! The proper rigid transformation from NewFromT_ to NewToT_ whose rotation and translation are of the kinds of those of RigidT_,
//! e.g. the result of a composition.
template <typename RigidT_, typename NewFromT_, typename NewToT_>
using PassiveRigidWithFrames = PassiveRigidOf<typename RigidT_::Rotation, typename RigidT_::Translation, NewFromT_, NewToT_>;

}  // namespace internal

/**
 * A passive proper rigid transformation from From to To, which first rotates, then translates: p -> R p + t. From and To must be
 * Euclidean (EuclideanCoordinateSystem), like those of its rotation. The rotation transforms from From to an intermediate
 * coordinate system with the origin of From and the axes of To, the translation from there to To, so the translation t is
 * expressed in To. This is Drake's RigidTransform X_AB = (R_AB, p_AoBo_A) for From = B and To = A
 * (https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rigid_transform.html). Featherstone's transform of spatial vectors
 * ^A X_B (http://royfeatherstone.org/spatial/v2/xforms.html), which also moves their point from the origin of B to that of A,
 * is adjoint(X_AB, ...), not transform() (see SpatialVelocity.hpp). The rotation R is a rotation, e.g. a
 * PassiveSpatialRotation, which checks that it is orthogonal with determinant 1 (see PassiveSpatialRotation::isValid()): the
 * inverse, (R^T, -R^T t), relies on it. PassiveProperRigidTransformation is the transformation of a rotation and a spatial
 * translation. Its compositions with rotations are defined in PassiveSpatialRotation.hpp.
 * The translation leaves vectors, covectors and tensors with two upper indices unchanged, so they are only rotated, e.g. a
 * covector w into w R^T and a covariance S into R S R^T, and it rejects the other tensors, e.g. an inertia, which may depend on
 * the origin (see PassiveTranslation). It leaves spatial vectors unchanged too, so X_AB re-expresses e.g. a spatial velocity
 * V_MBp_B in A about the same point, by R_AB, unlike adjoint(), which also moves the point to the origin of A.
 * It is made of two matrices, so it has no getImplementation(): the matrices of the value matrix backend are those of its parts,
 * getRotation().getImplementation() and getTranslation().getImplementation(), e.g. R_AB and p_AoBo_A of an Eigen::Isometry3d,
 * and it is constructed from its parts, which are constructed from them (see \guide{data-in-and-out/,Data in and out} in the user
 * guide).
 */
template <EuclideanCoordinateSystem FromT_, EuclideanCoordinateSystem ToT_, AnyRotation RotationT_, typename TranslationT_>
class PassiveProperRigidTransformationTemplate
    : public PassiveTransformation<PassiveProperRigidTransformationTemplate<FromT_, ToT_, RotationT_, TranslationT_>, FromT_, ToT_> {
 public:
  using Rotation = RotationT_;
  using Translation = TranslationT_;
  using ValueT = typename Rotation::ValueT;

  PassiveProperRigidTransformationTemplate() = default;
  PassiveProperRigidTransformationTemplate(Rotation rotation, Translation translation)
      : rotation_{std::move(rotation)}, translation_{std::move(translation)} {}

  void setRotation(const Rotation& rotation) { rotation_ = rotation; }
  const Rotation& getRotation() const { return rotation_; }

  void setTranslation(const Translation& translation) { translation_ = translation; }
  const Translation& getTranslation() const { return translation_; }

  /**
   * The inverse transformation, from To to From, (R^T, -R^T t), which only needs the transpose of the rotation (see
   * internal::invertRigid()). Its translation -R^T t is the vector from the origin of From to the origin of To, expressed in
   * From, the To of the inverse: not -t, unless R t = t.
   */
  auto inverse() const {
    return internal::invertRigid<internal::PassiveRigidWithFrames<PassiveProperRigidTransformationTemplate, ToT_, FromT_>>(*this);
  }

  //! Whether both transformations, which must transform between the same coordinate systems, are approximately equal: their
  //! rotations and their translations are compared with their isApprox().
  template <typename FromOtherT_, typename ToOtherT_, typename RotationOtherT_, typename TranslationOtherT_>
  bool isApprox(const PassiveProperRigidTransformationTemplate<FromOtherT_, ToOtherT_, RotationOtherT_, TranslationOtherT_>& other,
                const ValueT precision = Precision<ValueT>::value()) const {
    static_assert(internal::SameFrames<PassiveProperRigidTransformationTemplate, std::remove_cvref_t<decltype(other)>>::value);
    return rotation_.isApprox(other.getRotation(), precision) && translation_.isApprox(other.getTranslation(), precision);
  }

 private:
  Rotation rotation_;
  Translation translation_;
};

template <typename FromT_, typename ToT_, typename RotationT_, typename TranslationT_, typename Object>
struct TransformationTraits<PassiveProperRigidTransformationTemplate<FromT_, ToT_, RotationT_, TranslationT_>, Object> {
  static auto transform(const PassiveProperRigidTransformationTemplate<FromT_, ToT_, RotationT_, TranslationT_>& transformation,
                        const Object& object) {
    return transformation.getTranslation().transform(transformation.getRotation().transform(object));
  }
};

// The compositions X_AB * X_BC = X_AC of proper rigid transformations with each other and with translations are proper rigid
// transformations with a rotation and a translation of the kinds of those of the proper rigid operand (see internal/rigid.hpp).

template <typename FromLhsT_, typename ToLhsT_, typename RotationLhsT_, typename TranslationLhsT_, typename FromRhsT_, typename ToRhsT_,
          typename RotationRhsT_, typename TranslationRhsT_>
struct CompositionTraits<PassiveProperRigidTransformationTemplate<FromLhsT_, ToLhsT_, RotationLhsT_, TranslationLhsT_>,
                         PassiveProperRigidTransformationTemplate<FromRhsT_, ToRhsT_, RotationRhsT_, TranslationRhsT_>> {
  using LhsT = PassiveProperRigidTransformationTemplate<FromLhsT_, ToLhsT_, RotationLhsT_, TranslationLhsT_>;
  static auto compose(const LhsT& lhs,
                      const PassiveProperRigidTransformationTemplate<FromRhsT_, ToRhsT_, RotationRhsT_, TranslationRhsT_>& rhs) {
    return internal::composeRigid<internal::PassiveRigidWithFrames<LhsT, FromRhsT_, ToLhsT_>>(lhs, rhs);
  }
};

template <typename FromLhsT_, typename ToLhsT_, typename RotationLhsT_, typename TranslationLhsT_, int DimensionRhsV_,
          template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_, typename FromRhsT_, typename ToRhsT_,
          typename... UnitsRhsT_>
struct CompositionTraits<PassiveProperRigidTransformationTemplate<FromLhsT_, ToLhsT_, RotationLhsT_, TranslationLhsT_>,
                         PassiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>> {
  using LhsT = PassiveProperRigidTransformationTemplate<FromLhsT_, ToLhsT_, RotationLhsT_, TranslationLhsT_>;
  static auto compose(const LhsT& lhs,
                      const PassiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, FromRhsT_, ToRhsT_, UnitsRhsT_...>& rhs) {
    return internal::composeRigidAndTranslation<internal::PassiveRigidWithFrames<LhsT, FromRhsT_, ToLhsT_>>(lhs, rhs);
  }
};

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename FromLhsT_, typename ToLhsT_,
          typename... UnitsLhsT_, typename FromRhsT_, typename ToRhsT_, typename RotationRhsT_, typename TranslationRhsT_>
struct CompositionTraits<PassiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>,
                         PassiveProperRigidTransformationTemplate<FromRhsT_, ToRhsT_, RotationRhsT_, TranslationRhsT_>> {
  using RhsT = PassiveProperRigidTransformationTemplate<FromRhsT_, ToRhsT_, RotationRhsT_, TranslationRhsT_>;
  static auto compose(const PassiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, FromLhsT_, ToLhsT_, UnitsLhsT_...>& lhs,
                      const RhsT& rhs) {
    return internal::composeTranslationAndRigid<internal::PassiveRigidWithFrames<RhsT, FromRhsT_, ToLhsT_>>(lhs, rhs);
  }
};

//! @}

}  // namespace wuzp
