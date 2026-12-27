#include <array>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <Eigen/Geometry>

#include "wuzp/core/CoordinateSystem.hpp"
#include "wuzp/core/MatrixSize.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/ValuesWrapper.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/core/xyz.hpp"
#include "wuzp/trafo/ActiveLinearTransformation.hpp"
#include "wuzp/trafo/ActiveSpatialRotation.hpp"
#include "wuzp/trafo/ActiveTranslation.hpp"
#include "wuzp/trafo/Jacobian.hpp"
#include "wuzp/trafo/LorentzTransformation.hpp"
#include "wuzp/trafo/PassiveLinearTransformation.hpp"
#include "wuzp/trafo/PassiveProperRigidTransformation.hpp"
#include "wuzp/trafo/PassiveSpatialRotation.hpp"
#include "wuzp/trafo/PassiveTranslation.hpp"
#include "wuzp/trafo/SpatialVelocity.hpp"
#include "wuzp/trafo/internal/validity.hpp"
#include "wuzp/trafo/xyzw.hpp"

#include "coordinate_systems.hpp"
#include "ros_messages.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"
#include "throws.hpp"

using namespace wuzp;  // NOLINT

// The values in and out of wuzp (#88): getImplementation() returns the matrix of the value matrix backend of every type that wraps
// one, the explicit constructors take it back, and fromXyz(), toXyz(), fromXyzw() and toXyzw() convert from and into the objects
// of other libraries with the members x, y, z and w, e.g. the messages of ROS 2, which ros_messages.hpp mimics. The page
// docs/data-in-and-out.md shows this code with the Eigen backend.

namespace {

struct World {};
struct Camera {};
using WorldFrame = CoordinateSystem<World>;
using CameraFrame = CoordinateSystem<Camera>;

using PointInWorld = PositionPoint3<ValueMatrix, double, WorldFrame>;
using PointInCamera = PositionPoint3<ValueMatrix, double, CameraFrame>;
using PositionInWorld = PositionVector3<ValueMatrix, double, WorldFrame>;
using VelocityInWorld = VelocityVector3<ValueMatrix, double, WorldFrame>;
using AngularVelocityInWorld = AngularVelocityVector3<ValueMatrix, double, WorldFrame>;
using RotationWC = PassiveSpatialRotation3<ValueMatrix, double, CameraFrame, WorldFrame>;                  // R_WC, from Camera to World.
using TransformationWC = PassiveProperRigidTransformation3<ValueMatrix, double, CameraFrame, WorldFrame>;  // X_WC.
using TranslationWC = PassiveSpatialTranslation3<ValueMatrix, double, CameraFrame, WorldFrame>;
using LinearWC = PassiveLinearTransformation<3, ValueMatrix, double, CameraFrame, WorldFrame, Dimensionless>;
using ActiveRotation = ActiveSpatialRotation3<ValueMatrix, double, WorldFrame>;
using ActiveTranslationInWorld = ActiveSpatialTranslation3<ValueMatrix, double, WorldFrame>;
using ActiveLinearInWorld = ActiveLinearTransformation<2, 3, ValueMatrix, double, WorldFrame, Length>;
using JacobianAB = Jacobian<2, 3, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Length>;
using Boost = LorentzTransformation2<ValueMatrix, double, SpacetimeA, SpacetimeB>;

//! Whether getImplementation() of an ObjectT_ returns a reference to its ImplementationT, the matrix of the value matrix backend
//! with RowsV_ rows and ColsV_ columns, and that of a temporary ObjectT_ the matrix itself, moved out of it, so that it does not
//! refer to the destroyed temporary.
template <typename ObjectT_, int RowsV_, int ColsV_>
constexpr bool returnsImplementation =
    std::is_same_v<decltype(std::declval<const ObjectT_&>().getImplementation()), const typename ObjectT_::ImplementationT&> &&
    std::is_same_v<decltype(std::declval<ObjectT_>().getImplementation()), typename ObjectT_::ImplementationT> &&
    std::is_same_v<typename ObjectT_::ImplementationT, typename ValueMatrix<double, RowsV_, ColsV_>::ImplementationT>;

// Types with the members x, y and z and a member function w, which are not XyzMembers, like a quaternion with a data member w.
// NOLINTBEGIN(readability-identifier-naming)
struct XyzAndFunctionW {
  double x{0.0};
  double y{0.0};
  double z{0.0};
  [[nodiscard]] double w() const { return z; }
};
struct XyzAndOverloadedW {
  double x{0.0};
  double y{0.0};
  double z{0.0};
  [[nodiscard]] double w() const { return z; }
  double& w() { return x; }
};
// NOLINTEND(readability-identifier-naming)

//! The object constructed from the matrix of the backend of another one, the round trip ObjectT_{object.getImplementation()}.
template <typename ObjectT_>
ObjectT_ roundTrip(const ObjectT_& object) {
  return ObjectT_{object.getImplementation()};
}

//! The unit quaternion (x, y, z, w) / |(x, y, z, w)|, as a message.
ros_messages::Quaternion normalized(const double x, const double y, const double z, const double w) {
  const double norm = std::sqrt(x * x + y * y + z * z + w * w);
  return ros_messages::Quaternion{x / norm, y / norm, z / norm, w / norm};
}

std::vector<ros_messages::Quaternion> sampleQuaternions() {
  return {ros_messages::Quaternion{}, normalized(0.4, -0.2, 0.5, 0.7), normalized(-0.1, 0.9, 0.3, -0.2), normalized(0.0, 1.0, 0.0, 0.0),
          normalized(0.2, 0.1, -0.3, 0.9)};
}

}  // namespace

// Every type that wraps one value matrix returns it with getImplementation(), with every value matrix backend: e.g. an Eigen::Array
// with Eigen, a blitz::Array with Blitz++.
TEST(TestDataInAndOut, GetImplementation) {  // NOLINT
  static_assert(returnsImplementation<ValueMatrix<double, 3, 1>, 3, 1>);
  static_assert(returnsImplementation<Quantities<ValueMatrix<double, 3, 1>, TypeMatrix<3, 1, Length>>, 3, 1>);
  static_assert(returnsImplementation<PointInWorld, 3, 1>);
  static_assert(returnsImplementation<ActiveRotation, 3, 3>);
  static_assert(returnsImplementation<RotationWC, 3, 3>);
  static_assert(returnsImplementation<ActiveTranslationInWorld, 3, 1>);
  static_assert(returnsImplementation<TranslationWC, 3, 1>);
  static_assert(returnsImplementation<ActiveLinearInWorld, 3, 2>);
  static_assert(returnsImplementation<LinearWC, 3, 3>);
  static_assert(returnsImplementation<JacobianAB, 3, 2>);
  static_assert(returnsImplementation<LorentzTransformation4<ValueMatrix, double, SpacetimeA, SpacetimeB>, 4, 4>);

  // It is the matrix of the values, without the units and the coordinate systems.
  const PointInWorld point{1.0, 2.0, 3.0};
  EXPECT_EQ((ValueMatrix<double, 3, 1>{point.getImplementation()}), point.getValues());
  const RotationWC rotation{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  EXPECT_EQ((ValueMatrix<double, 3, 3>{rotation.getImplementation()}), rotation.getQuantities().getValues());

  // The matrix of a temporary, e.g. of a composition, is moved out of it, like its values and its quantities, so that it does not
  // refer to the destroyed temporary.
  static_assert(std::is_same_v<decltype(PointInWorld{}.getQuantities().getImplementation()), PointInWorld::ImplementationT>);
  const PointInWorld::ImplementationT matrix = PointInWorld{1.0, 2.0, 3.0}.getImplementation();
  EXPECT_EQ(PointInWorld{matrix}, point);
  const ActiveRotation quarterTurn{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  static_assert(std::is_same_v<decltype((quarterTurn * quarterTurn).getImplementation()), ActiveRotation::ImplementationT>);
  const ActiveRotation::ImplementationT halfTurn = (quarterTurn * quarterTurn).getImplementation();
  EXPECT_EQ(ActiveRotation{halfTurn}, (ActiveRotation{-1.0, 0.0, 0.0, 0.0, -1.0, 0.0, 0.0, 0.0, 1.0}));
}

// The explicit constructors take the matrix of the backend back, and add the units and the coordinate systems of the type: the
// round trip is the object, with every type and value matrix backend.
TEST(TestDataInAndOut, ConstructFromImplementation) {  // NOLINT
  const Quantities<ValueMatrix<double, 3, 1>, TypeMatrix<3, 1, Length, Length, Angle>> quantities{1.0, 2.0, 0.5};
  EXPECT_EQ(roundTrip(quantities), quantities);
  const PointInWorld point{1.0, 2.0, 3.0};
  EXPECT_EQ(roundTrip(point), point);
  const ForceCovector3<ValueMatrix, double, WorldFrame> force{1.0, 2.0, 3.0};
  EXPECT_EQ(roundTrip(force), force);
  const ActiveRotation activeRotation{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  EXPECT_EQ(roundTrip(activeRotation), activeRotation);
  const RotationWC rotation{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  EXPECT_EQ(roundTrip(rotation), rotation);
  const ActiveTranslationInWorld activeTranslation{1.0, 2.0, 3.0};
  EXPECT_EQ(roundTrip(activeTranslation), activeTranslation);
  const TranslationWC translation{1.0, 2.0, 3.0};
  EXPECT_EQ(roundTrip(translation), translation);
  const ActiveLinearInWorld activeLinear{1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  EXPECT_EQ(roundTrip(activeLinear), activeLinear);
  const LinearWC linear{2.0, 0.0, 0.0, 0.0, 3.0, 0.0, 1.0, 0.0, 1.0};
  EXPECT_EQ(roundTrip(linear), linear);
  const JacobianAB jacobian{1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  EXPECT_EQ(roundTrip(jacobian), jacobian);
  // A boost with gamma = 1.25 and beta gamma = 0.75, whose elements are exact.
  const Boost boost{1.25, -0.75, -0.75, 1.25};
  EXPECT_EQ(roundTrip(boost), boost);

  // Rigid transformations and spatial vectors are made of two matrices: they are reached through their parts.
  const TransformationWC transformation{TransformationWC::Rotation{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0},
                                        TransformationWC::Translation{1.0, 2.0, 3.0}};
  const TransformationWC fromParts{TransformationWC::Rotation{transformation.getRotation().getImplementation()},
                                   TransformationWC::Translation{transformation.getTranslation().getImplementation()}};
  EXPECT_EQ(fromParts.getRotation(), transformation.getRotation());
  EXPECT_EQ(fromParts.getTranslation(), transformation.getTranslation());
}

// The constructors copy the matrix of the backend, also with Blitz++, whose arrays share their values when they are copy
// constructed: the object does not change with the matrix it was constructed from.
TEST(TestDataInAndOut, ConstructFromImplementationCopiesIt) {  // NOLINT
  PointInWorld::ImplementationT matrix = PointInWorld{1.0, 2.0, 3.0}.getImplementation();
  const PointInWorld point{matrix};
  Coefficient<AccessImplementation<PointInWorld::ImplementationT>>::set(matrix, 0, 0, 4.0);
  EXPECT_EQ(point, (PointInWorld{1.0, 2.0, 3.0}));
  EXPECT_EQ(PointInWorld{matrix}, (PointInWorld{4.0, 2.0, 3.0}));
}

// Blitz++'s arrays share their elements with their copies and their views, e.g. a transpose: the constructor copies every array
// that a caller passes, also a temporary or a moved one, so that the object does not change when the source does. Eigen's and the
// archetype's matrices own their elements.
#if VALUES_IMPLEMENTATION == VALUES_IMPLEMENTATION_BLITZ
TEST(TestDataInAndOut, ConstructFromBlitzArrayNeverSharesIt) {  // NOLINT
  PointInWorld::ImplementationT row(1, 3);
  row(0, 0) = 1.0;
  row(0, 1) = 2.0;
  row(0, 2) = 3.0;
  const PointInWorld fromTemporaryView{row.transpose(1, 0)};
  const PointInWorld::ImplementationT view = row.transpose(1, 0);
  const PointInWorld fromView{view};
  PointInWorld::ImplementationT column = PointInWorld{1.0, 2.0, 3.0}.getImplementation();
  PointInWorld::ImplementationT shared(column);  // Shares the elements of column.
  const PointInWorld fromMoved{std::move(shared)};
  row(0, 0) = 4.0;
  column(0, 0) = 4.0;
  EXPECT_EQ(fromTemporaryView, (PointInWorld{1.0, 2.0, 3.0}));
  EXPECT_EQ(fromView, (PointInWorld{1.0, 2.0, 3.0}));
  EXPECT_EQ(fromMoved, (PointInWorld{1.0, 2.0, 3.0}));
}
#endif

// setImplementation() copies the matrix like the constructor, also into moved-from values, which are empty with Blitz++.
TEST(TestDataInAndOut, SetImplementation) {  // NOLINT
  using Values = ValueMatrix<double, 3, 1>;
  Values::ImplementationT matrix = Values{1.0, 2.0, 3.0}.getImplementation();
  Values values{4.0, 5.0, 6.0};
  const Values movedTo = std::move(values);
  values.setImplementation(matrix);  // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
  Coefficient<AccessImplementation<Values::ImplementationT>>::set(matrix, 0, 0, 7.0);
  EXPECT_EQ(values, (Values{1.0, 2.0, 3.0}));
  EXPECT_EQ(movedTo, (Values{4.0, 5.0, 6.0}));
}

// The size of a Blitz++ array is only known at run time: one of another size, whose elements the operations would read out of
// bounds, is rejected in every build (#94). The sizes of Eigen's and the archetype's matrices are part of their types.
#if VALUES_IMPLEMENTATION == VALUES_IMPLEMENTATION_BLITZ
TEST(TestDataInAndOut, ConstructFromBlitzArrayChecksItsSize) {  // NOLINT
  using Array = PointInWorld::ImplementationT;
  Array tooShort(2, 1);
  tooShort = 1.0;
  Array tooLong(4, 1);
  tooLong = 1.0;
  Array tooWide(3, 2);
  tooWide = 1.0;
  Array row(1, 3);
  row = 1.0;
  Array matching(3, 1);
  matching = 1.0;
  for (const Array& array : {tooShort, tooLong, tooWide, row, Array{}}) {
    EXPECT_TRUE(throwsInvalidArgument([&array] { return PointInWorld{array}; }));
    EXPECT_TRUE(throwsInvalidArgument([&array] { return ValueMatrix<double, 3, 1>{array + array}; }));
    EXPECT_TRUE(throwsInvalidArgument([&array] { return RotationWC::makeUnchecked(array); }));
    ValueMatrix<double, 3, 1> values{1.0, 2.0, 3.0};
    EXPECT_TRUE(throwsInvalidArgument([&array, &values] { return values.setImplementation(array); }));
    EXPECT_EQ(values, (ValueMatrix<double, 3, 1>{1.0, 2.0, 3.0}));
  }
  EXPECT_EQ(PointInWorld{matching}, (PointInWorld{1.0, 1.0, 1.0}));
  EXPECT_EQ((ValueMatrix<double, 3, 1>{matching + matching}), (ValueMatrix<double, 3, 1>{2.0, 2.0, 2.0}));
  EXPECT_EQ((ValueMatrix<double, 3, 1>{}.setImplementation(matching)), (ValueMatrix<double, 3, 1>{1.0, 1.0, 1.0}));

  // The size counts, not the indices, which need not start at zero.
  Array shifted(blitz::Range(1, 3), blitz::Range(1, 1));
  shifted = 1.0, 2.0, 3.0;
  EXPECT_EQ(PointInWorld{shifted}, (PointInWorld{1.0, 2.0, 3.0}));
  const ValueMatrix<double, 3, 1> doubled{shifted + shifted};
  EXPECT_EQ(doubled.get(0, 0), 2.0);
  EXPECT_EQ(doubled.get(2, 0), 6.0);

  // Unevaluated values of an expression are checked too.
  const auto expression = matching + matching;
  using Unevaluated = ValuesWrapper<MatrixSize<3, 1>, double, std::remove_const_t<decltype(expression)>>;
  EXPECT_EQ(Unevaluated{expression}.evaluate(), (ValueMatrix<double, 3, 1>{2.0, 2.0, 2.0}));
  const auto expressionOfOtherSize = tooLong + tooLong;
  EXPECT_TRUE(throwsInvalidArgument([&] { return Unevaluated{expressionOfOtherSize}; }));
}
#endif

// A rotation constructed from a matrix of the backend checks it in debug builds, like one constructed from its elements, and
// makeUnchecked() skips the check.
TEST(TestDataInAndOut, ConstructRotationFromImplementationChecksIt) {  // NOLINT
  const RotationWC::ImplementationT shear = ValueMatrix<double, 3, 3>{1.0, 5.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0}.getImplementation();
  EXPECT_EQ(throwsInvalidArgument([&shear] { return RotationWC{shear}; }), wuzp::internal::checksValidity);
  EXPECT_FALSE(RotationWC::makeUnchecked(shear).isValid());
  const Boost::ImplementationT scaling = ValueMatrix<double, 2, 2>{2.0, 0.0, 0.0, 2.0}.getImplementation();
  EXPECT_EQ(throwsInvalidArgument([&scaling] { return Boost{scaling}; }), wuzp::internal::checksValidity);
}

// The elements of a brace initializer are the rows of the matrix, one after the other, with every value matrix backend, whatever
// its storage order. The transpose of a rotation, e.g. its elements column by column, is the inverse rotation, which is valid too:
// it compiles, passes the check and is silently wrong.
TEST(TestDataInAndOut, BraceInitializersAreRowByRow) {  // NOLINT
  // R_WC rotates by pi/2 around z: the x axis of Camera is the y axis of World, the first column of R_WC.
  const RotationWC rotation{0.0, -1.0, 0.0,  //
                            1.0, 0.0,  0.0,  //
                            0.0, 0.0,  1.0};
  EXPECT_EQ(rotation.getQuantities().getValues().get(0, 1), -1.0);
  EXPECT_EQ(rotation.getQuantities().getValues().get(1, 0), 1.0);
  EXPECT_EQ(rotation.transform(PointInCamera{1.0, 0.0, 0.0}), (PointInWorld{0.0, 1.0, 0.0}));
  // The same elements column by column, e.g. of an array stored column by column, are those of R_CW, the inverse rotation.
  const RotationWC transposed{0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  EXPECT_TRUE(transposed.isValid());
  EXPECT_EQ(transposed.transform(PointInCamera{1.0, 0.0, 0.0}), (PointInWorld{0.0, -1.0, 0.0}));
}

// Raw arrays, e.g. of a C API, go in element by element, row by row, and out with get(), with every value matrix backend.
TEST(TestDataInAndOut, RawArrays) {  // NOLINT
  const std::array<double, 3> position{1.0, 2.0, 3.0};
  const PointInWorld point{position[0], position[1], position[2]};
  // A matrix stored row by row has the order of the brace initializer.
  const std::array<double, 9> rowMajor{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  const RotationWC rotation = std::apply([](const auto... elements) { return RotationWC{elements...}; }, rowMajor);
  EXPECT_EQ(rotation.transform(PointInCamera{1.0, 0.0, 0.0}), (PointInWorld{0.0, 1.0, 0.0}));

  const auto& values = point.getValues();
  const std::array<double, 3> out{values.get(0), values.get(1), values.get(2)};
  EXPECT_EQ(out, position);
}

// Only the matrices of the Eigen backend are Eigen arrays, which convert from and into Eigen's matrices and geometry types; with
// the other backends, Eigen's types go in and out element by element, like raw arrays.
#if VALUES_IMPLEMENTATION == VALUES_IMPLEMENTATION_EIGEN
TEST(TestDataInAndOut, Eigen) {  // NOLINT
  // Out: the matrices of the backend are Eigen arrays, whose matrix() is an Eigen::Matrix.
  const PointInWorld point{1.0, 2.0, 3.0};
  const Eigen::Vector3d vector = point.getImplementation().matrix();
  EXPECT_EQ(vector, Eigen::Vector3d(1.0, 2.0, 3.0));
  // In: explicitly, since the constructor adds the unit and the coordinate system.
  const PointInWorld fromVector{Eigen::Vector3d{1.0, 2.0, 3.0}};
  EXPECT_EQ(fromVector, point);

  // Rotations: the matrix, which the constructor checks in debug builds, and Eigen's quaternion (w, x, y, z).
  const Eigen::Quaterniond q_WC{Eigen::AngleAxisd{0.3, Eigen::Vector3d::UnitZ()}};
  const RotationWC rotation{q_WC.toRotationMatrix()};
  const RotationWC fromQuaternion = RotationWC::fromQuaternion(RotationWC::QuaternionT{q_WC.w(), q_WC.x(), q_WC.y(), q_WC.z()});
  EXPECT_TRUE(rotation.isApprox(fromQuaternion, 1e-15));
  const Eigen::Matrix3d R_WC = rotation.getImplementation().matrix();
  EXPECT_TRUE(Eigen::Quaterniond{R_WC}.isApprox(q_WC, 1e-15));

  // Rigid transformations, e.g. Eigen::Isometry3d, through their rotation and translation.
  Eigen::Isometry3d T_WC = Eigen::Isometry3d::Identity();
  T_WC.linear() = R_WC;
  T_WC.translation() = Eigen::Vector3d{1.0, 2.0, 3.0};
  const TransformationWC X_WC{TransformationWC::Rotation{T_WC.linear()}, TransformationWC::Translation{T_WC.translation()}};
  const Eigen::Vector3d inCamera{0.5, -1.0, 2.0};
  EXPECT_TRUE(X_WC.transform(PointInCamera{inCamera}).getImplementation().matrix().isApprox(T_WC * inCamera, 1e-15));
  Eigen::Isometry3d isometry = Eigen::Isometry3d::Identity();
  isometry.linear() = X_WC.getRotation().getImplementation().matrix();
  isometry.translation() = X_WC.getTranslation().getImplementation().matrix();
  EXPECT_TRUE(isometry.isApprox(T_WC, 1e-15));

  // Raw arrays through Eigen::Map, e.g. a matrix stored row by row, and a vector written into an array.
  const std::array<double, 9> rowMajor{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  const RotationWC fromArray{Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(rowMajor.data())};
  EXPECT_EQ(fromArray, (RotationWC{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0}));
  std::array<double, 3> out{};
  Eigen::Map<Eigen::Vector3d>(out.data()) = point.getImplementation().matrix();
  EXPECT_EQ(out, (std::array<double, 3>{1.0, 2.0, 3.0}));
}
#endif

// fromXyz() and toXyz() convert vectors and points from and into the objects of other libraries with the members x, y and z,
// e.g. geometry_msgs::msg::Point and Vector3 of ROS 2: the type states the units and the coordinate system.
TEST(TestDataInAndOut, FromAndToXyz) {  // NOLINT
  const ros_messages::Point pointMessage{1.0, 2.0, 3.0};
  const PointInWorld point = fromXyz<PointInWorld>(pointMessage);
  EXPECT_EQ(point, (PointInWorld{1.0, 2.0, 3.0}));
  const ros_messages::Point pointBack = toXyz<ros_messages::Point>(point);
  EXPECT_EQ(pointBack.x, 1.0);
  EXPECT_EQ(pointBack.y, 2.0);
  EXPECT_EQ(pointBack.z, 3.0);

  // A Vector3 is a vector, e.g. a velocity.
  const ros_messages::Vector3 velocityMessage{0.5, -0.5, 0.25};
  const VelocityInWorld velocity = fromXyz<VelocityInWorld>(velocityMessage);
  EXPECT_EQ(velocity, (VelocityInWorld{0.5, -0.5, 0.25}));
  const ros_messages::Vector3 velocityBack = toXyz<ros_messages::Vector3>(velocity);
  EXPECT_EQ(velocityBack.x, 0.5);
  EXPECT_EQ(velocityBack.y, -0.5);
  EXPECT_EQ(velocityBack.z, 0.25);

  // The members convert like the elements of the constructor, e.g. float members into double values, and the values into the
  // members only if their common type is the type of the member, e.g. float values into double members.
  EXPECT_EQ(fromXyz<PointInWorld>(ros_messages::Point32{1.5F, 2.5F, 3.5F}), (PointInWorld{1.5, 2.5, 3.5}));
  const ros_messages::Point fromFloats = toXyz<ros_messages::Point>(PositionPoint3<ValueMatrix, float, WorldFrame>{1.5F, 2.5F, 3.5F});
  EXPECT_EQ(fromFloats.x, 1.5);
  EXPECT_EQ(fromFloats.z, 3.5);

  // Only data members count, and a quaternion, which has a w, is not a vector.
  static_assert(XyzMembers<ros_messages::Point> && XyzMembers<ros_messages::Vector3> && XyzMembers<ros_messages::Point32>);
  static_assert(!XyzMembers<ros_messages::Quaternion> && !XyzMembers<PointInWorld> && !XyzMembers<Eigen::Vector3d>);
  static_assert(!XyzMembers<XyzAndFunctionW> && !XyzMembers<XyzAndOverloadedW>);
  static_assert(XyzwMembers<ros_messages::Quaternion> && !XyzwMembers<ros_messages::Point> && !XyzwMembers<Eigen::Quaterniond>);
}

// fromXyzw() and toXyzw() convert rotations from and into quaternions with the members x, y, z and w, in the conventions of tf2,
// which the tests do not depend on: the Hamilton quaternion (x, y, z, w) gives the matrix of tf2::Matrix3x3::setRotation()
// (https://github.com/ros2/geometry2/blob/rolling/tf2/include/tf2/LinearMath/Matrix3x3.hpp), which this test copies, row by row.
TEST(TestDataInAndOut, FromAndToXyzwFollowTf2) {  // NOLINT
  const auto tf2Matrix = [](const ros_messages::Quaternion& q) {
    const double s = 2.0 / (q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    const double xs = q.x * s;
    const double ys = q.y * s;
    const double zs = q.z * s;
    const double wx = q.w * xs;
    const double wy = q.w * ys;
    const double wz = q.w * zs;
    const double xx = q.x * xs;
    const double xy = q.x * ys;
    const double xz = q.x * zs;
    const double yy = q.y * ys;
    const double yz = q.y * zs;
    const double zz = q.z * zs;
    return ValueMatrix<double, 3, 3>{1.0 - (yy + zz), xy - wz, xz + wy, xy + wz,        1.0 - (xx + zz),
                                     yz - wx,         xz - wy, yz + wx, 1.0 - (xx + yy)};
  };
  for (const ros_messages::Quaternion& message : sampleQuaternions()) {
    const RotationWC rotation = fromXyzw<RotationWC>(message);
    EXPECT_TRUE(rotation.getQuantities().getValues().isApprox(tf2Matrix(message), 1e-14));
    // An active rotation with the same quaternion has the same matrix.
    EXPECT_TRUE(fromXyzw<ActiveRotation>(message).getQuantities().isApprox(rotation.getQuantities(), 1e-14));
    // The quaternion of the rotation is the unique one, with w >= 0: the message, or its negation, the same rotation.
    const ros_messages::Quaternion back = toXyzw<ros_messages::Quaternion>(rotation);
    const double sign = message.w < 0.0 ? -1.0 : 1.0;
    EXPECT_NEAR(back.x, sign * message.x, 1e-14);
    EXPECT_NEAR(back.y, sign * message.y, 1e-14);
    EXPECT_NEAR(back.z, sign * message.z, 1e-14);
    EXPECT_NEAR(back.w, sign * message.w, 1e-14);
  }
  // The default message is the identity, (0, 0, 0, 1).
  EXPECT_EQ(fromXyzw<RotationWC>(ros_messages::Quaternion{}), RotationWC{});
}

// The quaternions of messages are often only approximately of unit length, e.g. those of float32 sensors or of
// `static_transform_publisher --qz 0.7071 --qw 0.7071`, which tf2 accepts if their squared norm differs from 1 by less than 0.01
// (QUATERNION_NORMALIZATION_TOLERANCE in https://github.com/ros2/geometry2/blob/rolling/tf2/src/buffer_core.cpp): fromXyzw()
// normalizes them, and rejects the others in debug builds, like the other validity checks.
TEST(TestDataInAndOut, FromXyzwNormalizesQuaternionsThatTf2Accepts) {  // NOLINT
  const double halfAngle = std::numbers::pi / 4.0;
  const RotationWC quarterTurn = fromXyzw<RotationWC>(ros_messages::Quaternion{0.0, 0.0, std::sin(halfAngle), std::cos(halfAngle)});
  EXPECT_TRUE(fromXyzw<RotationWC>(ros_messages::Quaternion{0.0, 0.0, 0.7071, 0.7071}).isApprox(quarterTurn, 1e-14));
  const ros_messages::Quaternion fromFloats{0.0, 0.0, static_cast<double>(static_cast<float>(std::sin(0.3))),
                                            static_cast<double>(static_cast<float>(std::cos(0.3)))};
  const RotationWC fromDoubles = fromXyzw<RotationWC>(ros_messages::Quaternion{0.0, 0.0, std::sin(0.3), std::cos(0.3)});
  EXPECT_TRUE(fromXyzw<RotationWC>(fromFloats).isApprox(fromDoubles, 1e-6));
  EXPECT_TRUE(fromXyzw<RotationWC>(fromFloats).isValid());
  // tf2 accepts squared norms within 0.01 of 1, e.g. 1.008 and 0.992, and rejects the others, e.g. 1.012, 0.988, 4 and NaN.
  for (const double squaredNorm : {1.008, 0.992}) {
    EXPECT_TRUE(fromXyzw<RotationWC>(ros_messages::Quaternion{0.0, 0.0, 0.0, std::sqrt(squaredNorm)}).isApprox(RotationWC{}, 1e-15));
  }
  for (const double squaredNorm : {1.012, 0.988, 4.0, std::numeric_limits<double>::quiet_NaN()}) {
    EXPECT_EQ(throwsInvalidArgument(
                  [squaredNorm] { return fromXyzw<RotationWC>(ros_messages::Quaternion{0.0, 0.0, 0.0, std::sqrt(squaredNorm)}); }),
              wuzp::internal::checksValidity);
  }
}

// lookupTransform("world", "camera") of tf2_ros returns the transform of the data of the camera into the world, the "frame to
// which data should be transformed" first (tf2_ros/buffer_interface.hpp): a geometry_msgs::msg::TransformStamped with the
// frame_id "world" and the child_frame_id "camera", the pose of the camera in the world, which maps a point p in the camera to
// R p + t in the world (tf2::Transform::operator()). It is X_WC = (R_WC, p_WoCo_W) of Drake's monogram notation.
TEST(TestDataInAndOut, LookupTransform) {  // NOLINT
  ros_messages::TransformStamped message;
  message.transform.translation = ros_messages::Vector3{1.0, 2.0, 3.0};
  message.transform.rotation = ros_messages::Quaternion{0.0, 0.0, std::sin(std::numbers::pi / 4.0), std::cos(std::numbers::pi / 4.0)};

  const TransformationWC X_WC{fromXyzw<TransformationWC::Rotation>(message.transform.rotation),
                              TransformationWC::Translation{fromXyz<PositionInWorld>(message.transform.translation)}};
  // The rotation by pi/2 around z maps the x axis of the camera to the y axis of the world.
  EXPECT_TRUE(X_WC.transform(PointInCamera{1.0, 0.0, 0.0}).isApprox(PointInWorld{1.0, 3.0, 3.0}, 1e-15));
  EXPECT_TRUE(X_WC.transform(PointInCamera{0.0, 0.0, 0.0}).isApprox(PointInWorld{1.0, 2.0, 3.0}, 1e-15));

  ros_messages::TransformStamped back;
  back.transform.translation = toXyz<ros_messages::Vector3>(X_WC.getTranslation().getTensor());
  back.transform.rotation = toXyzw<ros_messages::Quaternion>(X_WC.getRotation());
  EXPECT_EQ(back.transform.translation.x, 1.0);
  EXPECT_EQ(back.transform.translation.y, 2.0);
  EXPECT_EQ(back.transform.translation.z, 3.0);
  EXPECT_NEAR(back.transform.rotation.z, message.transform.rotation.z, 1e-14);
  EXPECT_NEAR(back.transform.rotation.w, message.transform.rotation.w, 1e-14);
}

// A Twist has the linear part first, a spatial velocity the rotational part: it is constructed from its parts, and the type states
// the frames and the point, which the message does not.
TEST(TestDataInAndOut, Twist) {  // NOLINT
  // V_WCo_W.
  using SpatialVelocityWCW = SpatialVelocity<ValueMatrix, double, WorldFrame, CameraFrame, CameraFrame, WorldFrame>;
  ros_messages::Twist message;
  message.linear = ros_messages::Vector3{1.0, 2.0, 3.0};
  message.angular = ros_messages::Vector3{0.1, 0.2, 0.3};

  const SpatialVelocityWCW velocity{fromXyz<AngularVelocityInWorld>(message.angular), fromXyz<VelocityInWorld>(message.linear)};
  EXPECT_EQ(velocity.getRotational(), (AngularVelocityInWorld{0.1, 0.2, 0.3}));
  EXPECT_EQ(velocity.getTranslational(), (VelocityInWorld{1.0, 2.0, 3.0}));

  ros_messages::Twist back;
  back.linear = toXyz<ros_messages::Vector3>(velocity.getTranslational());
  back.angular = toXyz<ros_messages::Vector3>(velocity.getRotational());
  EXPECT_EQ(back.linear.x, 1.0);
  EXPECT_EQ(back.angular.z, 0.3);
}
