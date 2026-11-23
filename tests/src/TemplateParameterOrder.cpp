#include <type_traits>

#include <gtest/gtest.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/trafo/ActiveLinearTransformation.hpp"
#include "wuzp/trafo/ActiveProperRigidTransformation.hpp"
#include "wuzp/trafo/ActiveSpatialRotation.hpp"
#include "wuzp/trafo/ActiveTranslation.hpp"
#include "wuzp/trafo/Jacobian.hpp"
#include "wuzp/trafo/LorentzTransformation.hpp"
#include "wuzp/trafo/PassiveLinearTransformation.hpp"
#include "wuzp/trafo/PassiveProperRigidTransformation.hpp"
#include "wuzp/trafo/PassiveSpatialRotation.hpp"
#include "wuzp/trafo/PassiveTranslation.hpp"

#include "coordinate_systems.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

using namespace wuzp;  // NOLINT

// Every template takes the dimensions first, then the value matrix and its value type, then the coordinate systems, then the units,
// and a fixed-dimension alias is its template with the dimension in front (see "Order of template parameters" in DESIGN.md).

TEST(TestTemplateParameterOrder, TensorAliases) {  // NOLINT
  static_assert(
      std::is_same_v<DirectionVector2<ValueMatrix, double, CoordinateSystemA>, DirectionVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<DirectionVector3<ValueMatrix, double, CoordinateSystemA>, DirectionVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<PositionPoint2<ValueMatrix, double, CoordinateSystemA>, PositionPoint<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<PositionPoint3<ValueMatrix, double, CoordinateSystemA>, PositionPoint<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<PositionVector2<ValueMatrix, double, CoordinateSystemA>, PositionVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<PositionVector3<ValueMatrix, double, CoordinateSystemA>, PositionVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<VelocityVector2<ValueMatrix, double, CoordinateSystemA>, VelocityVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<VelocityVector3<ValueMatrix, double, CoordinateSystemA>, VelocityVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AccelerationVector2<ValueMatrix, double, CoordinateSystemA>,
                               AccelerationVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AccelerationVector3<ValueMatrix, double, CoordinateSystemA>,
                               AccelerationVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AngularVelocityVector2<ValueMatrix, double, CoordinateSystemA>,
                               AngularVelocityVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AngularVelocityVector3<ValueMatrix, double, CoordinateSystemA>,
                               AngularVelocityVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AngularAccelerationVector2<ValueMatrix, double, CoordinateSystemA>,
                               AngularAccelerationVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<AngularAccelerationVector3<ValueMatrix, double, CoordinateSystemA>,
                               AngularAccelerationVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<ForceVector2<ValueMatrix, double, CoordinateSystemA>, ForceVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<ForceVector3<ValueMatrix, double, CoordinateSystemA>, ForceVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<ForceCovector2<ValueMatrix, double, CoordinateSystemA>, ForceCovector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<ForceCovector3<ValueMatrix, double, CoordinateSystemA>, ForceCovector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<TorqueVector2<ValueMatrix, double, CoordinateSystemA>, TorqueVector<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(
      std::is_same_v<TorqueVector3<ValueMatrix, double, CoordinateSystemA>, TorqueVector<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<SpacetimePoint2<ValueMatrix, double, SpacetimeA>, SpacetimePoint<2, ValueMatrix, double, SpacetimeA>>);
  static_assert(std::is_same_v<SpacetimePoint3<ValueMatrix, double, SpacetimeA>, SpacetimePoint<3, ValueMatrix, double, SpacetimeA>>);
  static_assert(std::is_same_v<SpacetimePoint4<ValueMatrix, double, SpacetimeA>, SpacetimePoint<4, ValueMatrix, double, SpacetimeA>>);
  static_assert(std::is_same_v<SpacetimeVector2<ValueMatrix, double, SpacetimeA>, SpacetimeVector<2, ValueMatrix, double, SpacetimeA>>);
  static_assert(std::is_same_v<SpacetimeVector3<ValueMatrix, double, SpacetimeA>, SpacetimeVector<3, ValueMatrix, double, SpacetimeA>>);
  static_assert(std::is_same_v<SpacetimeVector4<ValueMatrix, double, SpacetimeA>, SpacetimeVector<4, ValueMatrix, double, SpacetimeA>>);
}

// The tensor aliases of one unit take it last, after the coordinate system.
TEST(TestTemplateParameterOrder, HomogeneousTensorAliases) {  // NOLINT
  static_assert(std::is_same_v<PositionVector<3, ValueMatrix, double, CoordinateSystemA>,
                               HomogeneousVector<3, ValueMatrix, double, CoordinateSystemA, Length>>);
  static_assert(std::is_same_v<PositionPoint<3, ValueMatrix, double, CoordinateSystemA>,
                               HomogeneousPoint<3, ValueMatrix, double, CoordinateSystemA, Length>>);
  static_assert(std::is_same_v<ForceCovector<3, ValueMatrix, double, CoordinateSystemA>,
                               HomogeneousCovector<3, ValueMatrix, double, CoordinateSystemA, Force>>);
}

TEST(TestTemplateParameterOrder, Rotations) {  // NOLINT
  static_assert(std::is_same_v<ActiveSpatialRotation2<ValueMatrix, double, CoordinateSystemA>,
                               ActiveSpatialRotation<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<ActiveSpatialRotation3<ValueMatrix, double, CoordinateSystemA>,
                               ActiveSpatialRotation<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<PassiveSpatialRotation2<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveSpatialRotation<2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
  static_assert(std::is_same_v<PassiveSpatialRotation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveSpatialRotation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
}

// The spatial translations are the translations by a length, which take the units last.
TEST(TestTemplateParameterOrder, Translations) {  // NOLINT
  static_assert(std::is_same_v<ActiveSpatialTranslation2<ValueMatrix, double, CoordinateSystemA>,
                               ActiveSpatialTranslation<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<ActiveSpatialTranslation3<ValueMatrix, double, CoordinateSystemA>,
                               ActiveSpatialTranslation<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<ActiveSpatialTranslation<3, ValueMatrix, double, CoordinateSystemA>,
                               ActiveTranslation<3, ValueMatrix, double, CoordinateSystemA, Length>>);
  static_assert(std::is_same_v<PassiveSpatialTranslation2<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveSpatialTranslation<2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
  static_assert(std::is_same_v<PassiveSpatialTranslation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveSpatialTranslation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
  static_assert(std::is_same_v<PassiveSpatialTranslation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveTranslation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Length>>);
}

TEST(TestTemplateParameterOrder, ProperRigidTransformations) {  // NOLINT
  static_assert(std::is_same_v<ActiveProperRigidTransformation2<ValueMatrix, double, CoordinateSystemA>,
                               ActiveProperRigidTransformation<2, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<ActiveProperRigidTransformation3<ValueMatrix, double, CoordinateSystemA>,
                               ActiveProperRigidTransformation<3, ValueMatrix, double, CoordinateSystemA>>);
  static_assert(std::is_same_v<PassiveProperRigidTransformation2<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveProperRigidTransformation<2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
  static_assert(std::is_same_v<PassiveProperRigidTransformation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>,
                               PassiveProperRigidTransformation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>>);
}

TEST(TestTemplateParameterOrder, LorentzTransformations) {  // NOLINT
  static_assert(std::is_same_v<LorentzTransformation2<ValueMatrix, double, SpacetimeA, SpacetimeB>,
                               LorentzTransformation<2, ValueMatrix, double, SpacetimeA, SpacetimeB>>);
  static_assert(std::is_same_v<LorentzTransformation3<ValueMatrix, double, SpacetimeA, SpacetimeB>,
                               LorentzTransformation<3, ValueMatrix, double, SpacetimeA, SpacetimeB>>);
  static_assert(std::is_same_v<LorentzTransformation4<ValueMatrix, double, SpacetimeA, SpacetimeB>,
                               LorentzTransformation<4, ValueMatrix, double, SpacetimeA, SpacetimeB>>);
}

// The coordinate systems of a passive transformation are From, then To: the order of the map, not of Drake's monogram notation,
// e.g. X_BA is PassiveProperRigidTransformation3<VM, T, A, B>.
TEST(TestTemplateParameterOrder, FromThenTo) {  // NOLINT
  using Rotation = PassiveSpatialRotation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>;
  static_assert(std::is_same_v<Rotation::From, CoordinateSystemA> && std::is_same_v<Rotation::To, CoordinateSystemB>);
  using Translation = PassiveSpatialTranslation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>;
  static_assert(std::is_same_v<Translation::From, CoordinateSystemA> && std::is_same_v<Translation::To, CoordinateSystemB>);
  using Rigid = PassiveProperRigidTransformation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>;
  static_assert(std::is_same_v<Rigid::From, CoordinateSystemA> && std::is_same_v<Rigid::To, CoordinateSystemB>);
  using Lorentz = LorentzTransformation4<ValueMatrix, double, SpacetimeA, SpacetimeB>;
  static_assert(std::is_same_v<Lorentz::From, SpacetimeA> && std::is_same_v<Lorentz::To, SpacetimeB>);
  using Linear = PassiveLinearTransformation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Dimensionless>;
  static_assert(std::is_same_v<Linear::From, CoordinateSystemA> && std::is_same_v<Linear::To, CoordinateSystemB>);
  using JacobianAB = Jacobian<3, 2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Dimensionless>;
  static_assert(std::is_same_v<JacobianAB::From, CoordinateSystemA> && std::is_same_v<JacobianAB::To, CoordinateSystemB>);
}

// The templates with two dimensions, which have no fixed-dimension aliases, take the number of columns of their matrix first, the
// dimension of From, then the number of rows, and their units row by row.
TEST(TestTemplateParameterOrder, LinearTransformationsAndJacobians) {  // NOLINT
  using Matrix =
      Quantities<ValueMatrix<double, 2, 3>, TypeMatrix<2, 3, Dimensionless, Length, Dimensionless, Dimensionless, Dimensionless, Length>>;
  static_assert(std::is_same_v<Jacobian<3, 2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Dimensionless, Length,
                                        Dimensionless, Dimensionless, Dimensionless, Length>::QuantitiesT,
                               Matrix>);
  static_assert(std::is_same_v<ActiveLinearTransformation<3, 2, ValueMatrix, double, CoordinateSystemA, Dimensionless, Length,
                                                          Dimensionless, Dimensionless, Dimensionless, Length>::QuantitiesT,
                               Matrix>);
  static_assert(
      std::is_same_v<PassiveLinearTransformation<3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Dimensionless>::QuantitiesT,
                     Quantities<ValueMatrix<double, 3, 3>, TypeMatrix<3, 3, Dimensionless>>>);
}
