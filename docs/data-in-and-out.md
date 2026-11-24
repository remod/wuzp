# Data in and out

Code bases adopt *wuzp* one API boundary at a time, so values come in from Eigen, raw arrays or ROS 2 messages and leave into them again.
Every type of *wuzp* that wraps one matrix returns the matrix of its value matrix backend with `getImplementation()`, and its explicit constructor takes such a matrix back, adding the units and the coordinate systems that the type states.
ROS 2 messages convert with `fromXyz()`, `toXyz()`, `fromXyzw()` and `toXyzw()`, which only use their members `x`, `y`, `z` and `w`: *wuzp* does not depend on ROS 2.

The code on this page is from the test [`tests/src/DataInAndOut.cpp`](https://github.com/remod/wuzp/blob/master/tests/src/DataInAndOut.cpp), here for the Eigen backend and *wuzp*'s own units.
The test checks the ROS 2 conversions with plain structs that mimic the messages; the ROS 2 snippets call the same functions with the messages.
The snippets use these types:

```cpp
#include <wuzp/wuzp.hpp>
#include <wuzp_eigen/ValueMatrix.hpp>
#include <wuzp_units/Unit.hpp>

using wuzp_eigen::ValueMatrix;

struct World {};
struct Camera {};
using WorldFrame = wuzp::CoordinateSystem<World>;
using CameraFrame = wuzp::CoordinateSystem<Camera>;

using PointInWorld = wuzp::PositionPoint3<ValueMatrix, double, WorldFrame>;
using PointInCamera = wuzp::PositionPoint3<ValueMatrix, double, CameraFrame>;
using PositionInWorld = wuzp::PositionVector3<ValueMatrix, double, WorldFrame>;
using VelocityInWorld = wuzp::VelocityVector3<ValueMatrix, double, WorldFrame>;
using AngularVelocityInWorld = wuzp::AngularVelocityVector3<ValueMatrix, double, WorldFrame>;
using RotationWC = wuzp::PassiveSpatialRotation3<ValueMatrix, double, CameraFrame, WorldFrame>;  // R_WC, from Camera to World.
using TransformationWC = wuzp::PassiveProperRigidTransformation3<ValueMatrix, double, CameraFrame, WorldFrame>;  // X_WC.
```

## Out: `getImplementation()`

| Type | `getImplementation()` returns |
| --- | --- |
| `Quantities` and `Tensor`, e.g. `PositionPoint3` or `ForceCovector3` | the matrix of the components: a column for a vector or a point, a row for a covector |
| Rotations, Lorentz transformations, linear transformations and Jacobians | the matrix of the transformation |
| Translations | the vector of the translation |
| Proper rigid transformations | none: `getRotation().getImplementation()` and `getTranslation().getImplementation()` |
| Spatial vectors, e.g. `SpatialVelocity` | none: `getRotational().getImplementation()` and `getTranslational().getImplementation()` |

It has the same name with every value matrix backend, and returns the backend's own matrix, the type's `ImplementationT`: an `Eigen::Array` with `wuzp_eigen` and a `blitz::Array` with `wuzp_blitz`, with the semantics of that library, e.g. a copy of a `blitz::Array` shares its values.
It refers to the values of the object, so copy it before the object is destroyed; a temporary, e.g. a composition `(R_AB * R_BC).getImplementation()`, moves its matrix out instead.
An `Eigen::Array` becomes an `Eigen::Matrix` with `matrix()`:

```cpp
const PointInWorld point{1.0, 2.0, 3.0};
const Eigen::Vector3d vector = point.getImplementation().matrix();
```

## In: the explicit constructors

```cpp
const PointInWorld fromVector{Eigen::Vector3d{1.0, 2.0, 3.0}};
```

The constructors take what `getImplementation()` returns, and everything that the backend's matrix is constructible from, e.g. an `Eigen::Vector3d` or an Eigen expression for the `Eigen::Array` of a three-dimensional vector.
They are explicit, since they add the units and the coordinate systems, which the matrix does not have.
They copy the matrix, also a temporary or a moved one, so the object never shares its elements with it, also not with a `blitz::Array` that is a view of another one, e.g. its transpose, or shares its elements with its copies.
Rotations and Lorentz transformations check their matrix in debug builds, like the matrix of their elements, and `makeUnchecked()` skips the check (see [Validity of rotations and Lorentz transformations](concepts/transformations.md#validity-of-rotations-and-lorentz-transformations)).
A size that is only known at run time is not checked: that of a `blitz::Array` not at all ([#94](https://github.com/remod/wuzp/issues/94)), and that of a dynamic Eigen matrix or map, e.g. an `Eigen::VectorXd` or an `Eigen::Map<const Eigen::VectorXd>`, only by Eigen's assertions in debug builds (see [Limitations](limitations.md)).
A pointer or a C array does not compile, e.g. `RotationWC{rowMajor.data()}`: Eigen would read it column by column, which gives the transpose of a rotation, and as far as the matrix reaches, also beyond a buffer that is too short.
Map it with the storage order of the buffer instead, or pass its elements (see [Raw arrays](#raw-arrays)).

There is no `fromImplementation()`: the constructor that takes the elements of a matrix passes a single argument that is neither an element nor values, quantities or a tensor on to the backend's matrix, so the same constructor takes a matrix of the backend (see [Values in and out](https://github.com/remod/wuzp/blob/master/DESIGN.md#values-in-and-out) in the design notes).

## Eigen

Rotations convert through their matrix, which the constructor checks in debug builds, or through their quaternion, whose constructor takes `(w, x, y, z)` both in Eigen and in *wuzp* (see [Conventions](conventions.md#rotations)).
Rigid transformations, e.g. an `Eigen::Isometry3d`, convert through their rotation and their translation:

```cpp
const Eigen::Quaterniond q_WC{Eigen::AngleAxisd{0.3, Eigen::Vector3d::UnitZ()}};
const RotationWC rotation{q_WC.toRotationMatrix()};
const RotationWC fromQuaternion = RotationWC::fromQuaternion(RotationWC::QuaternionT{q_WC.w(), q_WC.x(), q_WC.y(), q_WC.z()});
const Eigen::Matrix3d R_WC = rotation.getImplementation().matrix();

Eigen::Isometry3d T_WC = Eigen::Isometry3d::Identity();
T_WC.linear() = R_WC;
T_WC.translation() = Eigen::Vector3d{1.0, 2.0, 3.0};
const TransformationWC X_WC{TransformationWC::Rotation{T_WC.linear()}, TransformationWC::Translation{T_WC.translation()}};
Eigen::Isometry3d isometry = Eigen::Isometry3d::Identity();
isometry.linear() = X_WC.getRotation().getImplementation().matrix();
isometry.translation() = X_WC.getTranslation().getImplementation().matrix();
```

With the other value matrix backends, Eigen's types go in and out element by element, like raw arrays.

## Raw arrays

Raw arrays, e.g. of a C API, go in element by element, row by row, and out with `get()`, with every value matrix backend:

```cpp
const std::array<double, 3> position{1.0, 2.0, 3.0};
const PointInWorld point{position[0], position[1], position[2]};
const std::array<double, 9> rowMajor{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
const RotationWC rotation = std::apply([](const auto... elements) { return RotationWC{elements...}; }, rowMajor);

const auto& values = point.getValues();
const std::array<double, 3> out{values.get(0), values.get(1), values.get(2)};
```

With Eigen, `Eigen::Map` maps them, with the storage order of the array:

```cpp
const RotationWC fromArray{Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(rowMajor.data())};
std::array<double, 3> out{};
Eigen::Map<Eigen::Vector3d>(out.data()) = point.getImplementation().matrix();
```

## Brace initializers are row by row

The elements of a brace initializer are the rows of the matrix, one after the other, like Eigen's comma initializer, with every value matrix backend, whatever the order in which it stores them: Eigen stores matrices column by column.

```cpp
// R_WC rotates by pi/2 around z: the x axis of Camera is the y axis of World, the first column of R_WC.
const RotationWC rotation{0.0, -1.0, 0.0,  //
                          1.0, 0.0,  0.0,  //
                          0.0, 0.0,  1.0};
rotation.transform(PointInCamera{1.0, 0.0, 0.0})  // (0, 1, 0) in World.

// The same elements column by column are those of R_CW, the inverse rotation.
const RotationWC transposed{0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
transposed.isValid()                                // true
transposed.transform(PointInCamera{1.0, 0.0, 0.0})  // (0, -1, 0) in World: silently wrong.
```

A matrix stored column by column, e.g. the `data()` of an `Eigen::Matrix3d` or an OpenGL matrix, written element by element into a brace initializer is its transpose.
The transpose of a rotation is the inverse rotation, which is orthogonal with determinant 1 too: it compiles, passes the validity check, and is silently wrong.
Use `Eigen::Map` with the storage order of the array instead, or the parameters of the rotation, e.g. its quaternion.

## ROS 2

`<wuzp/core/xyz.hpp>` converts three-dimensional vectors and points from and into any type with the data members `x`, `y` and `z`, and `<wuzp/trafo/xyzw.hpp>` three-dimensional rotations from and into any type with the data members `x`, `y`, `z` and `w`, e.g. the messages of [geometry_msgs](https://github.com/ros2/common_interfaces/tree/rolling/geometry_msgs/msg):

| Message | *wuzp* | Conversion |
| --- | --- | --- |
| `Point`, "the position of a point in free space" | a point, e.g. `PositionPoint3` | `fromXyz<PointInWorld>(message)`, `toXyz<geometry_msgs::msg::Point>(point)` |
| `Vector3`, which "is semantically different than a point" | a vector, e.g. `VelocityVector3` | `fromXyz<VelocityInWorld>(message)`, `toXyz<geometry_msgs::msg::Vector3>(velocity)` |
| `Quaternion`, `(x, y, z, w)` | a rotation, `fromQuaternion((w, x, y, z))` | `fromXyzw<RotationWC>(message)`, `toXyzw<geometry_msgs::msg::Quaternion>(rotation)` |
| `TransformStamped` of `lookupTransform("world", "camera")` | `X_WC`, `PassiveProperRigidTransformation3<..., Camera, World>` | through its rotation and its translation |
| `Twist` | `SpatialVelocity`, with the rotational part first | through its parts |

The type states the units and the coordinate systems, which the message does not, e.g. the `frame_id` of a stamped message names the coordinate system.
ROS uses SI units, e.g. metres and radians ([REP 103](https://www.ros.org/reps/rep-0103.html)), the coherent units of *wuzp*, so the values convert without factors; values in other units convert with `fromUnit()` (see [Non-coherent units at the boundary](concepts/units.md#non-coherent-units-at-the-boundary)).
The members convert like the elements of the constructor, and the values into the members only if their common type is the type of the member, e.g. not `double` values into the `float` members of a `Point32`.

**Quaternions.**
The quaternions of ROS 2 and *wuzp* follow Hamilton's convention, but ROS 2 stores `w` last: "In ROS 2, `w` is last, but in some libraries like Eigen, `w` can be placed at the first position" ([Quaternion fundamentals](https://docs.ros.org/en/jazzy/Tutorials/Intermediate/Tf2/Quaternion-Fundamentals.html)).
tf2 multiplies quaternions with the Hamilton product, rotates a vector `v` into `q v q^-1`, and its matrix of a quaternion is that of Eigen's `toRotationMatrix()` (`operator*=`, `quatRotate()` and `Matrix3x3::setRotation()` in [tf2/LinearMath](https://github.com/ros2/geometry2/tree/rolling/tf2/include/tf2/LinearMath)), which the test checks against the formula of `setRotation()`.
The quaternions of messages are often only approximately of unit length, e.g. those of float32 sensors or of `static_transform_publisher --qz 0.7071 --qw 0.7071`, which tf2 accepts: it only rejects a quaternion whose squared norm differs from 1 by 0.01 or more (`QUATERNION_NORMALIZATION_TOLERANCE` in [buffer_core.cpp](https://github.com/ros2/geometry2/blob/rolling/tf2/src/buffer_core.cpp)), and does not normalize the others.
So `fromXyzw()` normalizes the quaternion, unlike `fromQuaternion()`, which only takes quaternions of unit length up to `ValidityTolerance`, e.g. `1e-9` for `double`, and throws `std::invalid_argument` in debug builds, like the other validity checks, for those that tf2 rejects.
`toXyzw()` returns the unique quaternion of the rotation, with `w >= 0`.

**Transforms.**
`lookupTransform("world", "camera")` of `tf2_ros::Buffer` takes "the frame to which data should be transformed" first and "the frame where the data originated" second ([buffer_interface.hpp](https://github.com/ros2/geometry2/blob/rolling/tf2_ros/include/tf2_ros/buffer_interface.hpp)).
It returns a `TransformStamped` with the `frame_id` "world" and the `child_frame_id` "camera", the "translation and rotation in 3-dimensions of child_frame_id from header.frame_id": the pose of the camera in the world, which maps a point `p` of the camera to `R p + t` in the world.
This is `X_WC = (R_WC, p_WoCo_W)` in Drake's monogram notation, the passive proper rigid transformation from `Camera` to `World` (see [Conventions](conventions.md#active-and-passive-transformations)), and `lookupTransform("camera", "world")` is `X_WC.inverse()`:

```cpp
#include <geometry_msgs/msg/point.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>

const geometry_msgs::msg::TransformStamped message = buffer.lookupTransform("world", "camera", tf2::TimePointZero);
const TransformationWC X_WC{wuzp::fromXyzw<TransformationWC::Rotation>(message.transform.rotation),
                            TransformationWC::Translation{wuzp::fromXyz<PositionInWorld>(message.transform.translation)}};
const PointInWorld pointInWorld = X_WC.transform(wuzp::fromXyz<PointInCamera>(pointInCameraMessage));

geometry_msgs::msg::TransformStamped back;
back.header = message.header;
back.child_frame_id = message.child_frame_id;
back.transform.translation = wuzp::toXyz<geometry_msgs::msg::Vector3>(X_WC.getTranslation().getTensor());
back.transform.rotation = wuzp::toXyzw<geometry_msgs::msg::Quaternion>(X_WC.getRotation());
```

With the Eigen backend, `tf2::transformToEigen()` of tf2_eigen returns the `Eigen::Isometry3d` of a `TransformStamped`, which converts like in the section on Eigen.

**Twists.**
A `Twist` has its linear part first, a spatial velocity its rotational part, so it converts through its parts; the type states the frames and the point, which depend on where the twist comes from:

```cpp
using SpatialVelocityWCW = wuzp::SpatialVelocity<ValueMatrix, double, WorldFrame, CameraFrame, CameraFrame, WorldFrame>;  // V_WCo_W
const SpatialVelocityWCW velocity{wuzp::fromXyz<AngularVelocityInWorld>(twist.angular), wuzp::fromXyz<VelocityInWorld>(twist.linear)};
twist.linear = wuzp::toXyz<geometry_msgs::msg::Vector3>(velocity.getTranslational());
twist.angular = wuzp::toXyz<geometry_msgs::msg::Vector3>(velocity.getRotational());
```

**What does not compile.**
The types of tf2, e.g. `tf2::Vector3` and `tf2::Quaternion`, have the functions `x()`, `y()`, `z()` and `w()` rather than data members: convert them into messages first, with `tf2::toMsg()`.
A type with a member `w`, also a member function, is not a vector, and members that are bit-fields are not supported.

```cpp
wuzp::fromXyz<PositionInWorld>(pose.orientation)           // Error: a quaternion has a w, it is not a vector.
wuzp::fromXyz<wuzp::PositionVector2<...>>(point)           // Error: fromXyz and toXyz convert three-dimensional vectors and points.
wuzp::toXyz<geometry_msgs::msg::Point32>(point)            // Error: double values for float members.
wuzp::toXyzw<geometry_msgs::msg::Quaternion>(X_WC)         // Error: through X_WC.getRotation().
```
