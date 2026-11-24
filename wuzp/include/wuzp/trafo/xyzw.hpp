#pragma once

#include <cmath>
#include <stdexcept>
#include <type_traits>

#include "wuzp/core/concepts.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/core/xyz.hpp"
#include "wuzp/trafo/internal/rotation_parameterizations.hpp"
#include "wuzp/trafo/internal/validity.hpp"
#include "wuzp/trafo/traits.hpp"

// Conversions of three-dimensional rotations from and into the quaternions of other libraries with the members x, y, z and w,
// e.g. the message geometry_msgs::msg::Quaternion of ROS 2, where values enter and leave wuzp, like those of vectors and points
// in wuzp/core/xyz.hpp. They only use the members, so wuzp does not depend on these libraries (see "Values in and out" in
// DESIGN.md).

namespace wuzp {

//! \addtogroup transformations
//! @{

/**
 * A type with the arithmetic data members x, y, z and w, e.g. the quaternion geometry_msgs::msg::Quaternion of ROS 2
 * (https://github.com/ros2/common_interfaces/blob/rolling/geometry_msgs/msg/Quaternion.msg), whose objects fromXyzw() and
 * toXyzw() convert. Members that are functions, e.g. x() of tf2::Quaternion or Eigen::Quaternion, are not data members: such a
 * type is converted into a message first, e.g. with tf2::toMsg(). Bit-fields are not supported: toXyzw() assigns the members
 * through references.
 */
template <typename T>
concept XyzwMembers =
    internal::HasArithmeticXyzMembers<T> && requires(const T& object) { requires ArithmeticValue<std::remove_cv_t<decltype(object.w)>>; };

namespace internal {

//! The tolerance of tf2 for the squared norm of a quaternion, |x^2 + y^2 + z^2 + w^2 - 1| < 0.01: QUATERNION_NORMALIZATION_TOLERANCE
//! of BufferCore::setTransform(), which ignores a transform with a quaternion outside it ("TF_DENORMALIZED_QUATERNION",
//! https://github.com/ros2/geometry2/blob/rolling/tf2/src/buffer_core.cpp), and does not normalize the quaternions inside it.
inline constexpr double tf2QuaternionTolerance = 10e-3;

}  // namespace internal

/**
 * The three-dimensional rotation RotationT_, e.g. a PassiveSpatialRotation3, of a quaternion with the members x, y, z and w (see
 * XyzwMembers), the vector part (x, y, z) and the real part w, e.g. a geometry_msgs::msg::Quaternion of ROS 2: the rotation
 * fromQuaternion() of the normalized quaternion (w, x, y, z), whose real part wuzp takes first. Both follow Hamilton's convention:
 * tf2 multiplies quaternions with the Hamilton product, rotates a vector v into q v q^-1 and constructs the matrix of
 * Eigen::Quaternion::toRotationMatrix() (operator*=, quatRotate() and Matrix3x3::setRotation() in tf2/LinearMath,
 * https://github.com/ros2/geometry2/tree/rolling/tf2/include/tf2/LinearMath), and ROS 2 stores w last, "in some libraries like
 * Eigen, w can be placed at the first position" (https://docs.ros.org/en/jazzy/Tutorials/Intermediate/Tf2/Quaternion-Fundamentals.html).
 * The quaternion of a passive rotation describes its matrix R_AB for From = B and To = A, the orientation of B relative to A,
 * like the rotation of a geometry_msgs::msg::TransformStamped with the frame_id A and the child_frame_id B, e.g. of
 * lookupTransform("A", "B") of tf2_ros (see \guide{data-in-and-out/,Data in and out} in the user guide).
 * The quaternions of messages are often only approximately of unit length, e.g. those of float32 sensors or of
 * `static_transform_publisher --qz 0.7071 --qw 0.7071`, which tf2 accepts, so the quaternion is normalized, unlike by
 * fromQuaternion(), which only takes quaternions of unit length up to ValidityTolerance.
 * @throws std::invalid_argument In debug builds, like the other validity checks, if tf2 rejects the quaternion: if its squared
 * norm differs from 1 by 0.01 or more (tf2's QUATERNION_NORMALIZATION_TOLERANCE, internal::tf2QuaternionTolerance), or is NaN.
 */
template <AnyRotation RotationT_, XyzwMembers XyzwT_>
auto fromXyzw(const XyzwT_& quaternion) {
  using ValueT = typename RotationT_::ValueT;
  static_assert(internal::RequireParameterizable<Rows<typename RotationT_::QuantitiesT>::value, ValueT>::value);
  const typename RotationT_::QuaternionT elements{quaternion.w, quaternion.x, quaternion.y, quaternion.z};
  const ValueT squaredNorm = elements.getValues().squaredNorm();
  if constexpr (internal::checksValidity) {
    if (!(std::abs(squaredNorm - ValueT{1}) < static_cast<ValueT>(internal::tf2QuaternionTolerance))) {
      throw std::invalid_argument("The quaternion must have unit length up to the tolerance of tf2, |x^2 + y^2 + z^2 + w^2 - 1| < 0.01.");
    }
  }
  return RotationT_::fromQuaternion(elements / std::sqrt(squaredNorm));
}

/**
 * The quaternion XyzwT_ with the members x, y, z and w (see XyzwMembers) of a three-dimensional rotation, the inverse of
 * fromXyzw(), e.g. a geometry_msgs::msg::Quaternion of ROS 2: the unique quaternion of toQuaternion(), with w >= 0, whose real
 * part is assigned to w. XyzwT_ is default constructed, and its members are assigned the elements, converted only if their common
 * type with the value type is the type of the member (see internal::assignMember()), e.g. not double values into float members.
 */
template <XyzwMembers XyzwT_, AnyRotation RotationT_>
auto toXyzw(const RotationT_& rotation) {
  const auto values = rotation.toQuaternion().getValues();
  XyzwT_ xyzw{};
  internal::assignMember(xyzw.x, values.template get<1, 0>());
  internal::assignMember(xyzw.y, values.template get<2, 0>());
  internal::assignMember(xyzw.z, values.template get<3, 0>());
  internal::assignMember(xyzw.w, values.template get<0, 0>());
  return xyzw;
}

//! @}

}  // namespace wuzp
