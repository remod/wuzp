#pragma once

#include <type_traits>

#include "wuzp/core/Indices.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"

// Conversions of three-dimensional vectors and points from and into the types of other libraries with the members x, y and z,
// e.g. the messages geometry_msgs::msg::Point and Vector3 of ROS 2, where values enter and leave wuzp. They only use the members,
// so wuzp does not depend on these libraries (see "Values in and out" in DESIGN.md). wuzp/trafo/xyzw.hpp converts rotations from
// and into quaternions with the members x, y, z and w.

namespace wuzp {

//! \addtogroup points_vectors_and_tensors
//! @{

namespace internal {

//! Whether T has a member w: a data member, a member function, e.g. w() of tf2::Quaternion or Eigen::Quaternion, or a static
//! member.
template <typename T>
concept HasMemberW = requires(const T& object) { object.w; } || requires { &T::w; } || requires(const T& object) { object.w(); };

//! Whether T has the arithmetic data members x, y and z, which XyzMembers and XyzwMembers require.
template <typename T>
concept HasArithmeticXyzMembers = requires(const T& object) {
  requires ArithmeticValue<std::remove_cv_t<decltype(object.x)>>;
  requires ArithmeticValue<std::remove_cv_t<decltype(object.y)>>;
  requires ArithmeticValue<std::remove_cv_t<decltype(object.z)>>;
};

}  // namespace internal

/**
 * A type with the arithmetic data members x, y and z, and no member w, e.g. geometry_msgs::msg::Point or Vector3 of ROS 2
 * (https://github.com/ros2/common_interfaces/tree/rolling/geometry_msgs/msg), whose objects fromXyz() and toXyz() convert. A
 * type with a member w, e.g. the quaternion geometry_msgs::msg::Quaternion, is not one, also if w is a member function, so that
 * e.g. the orientation of a pose cannot be converted into a vector by mistake (see XyzwMembers). Members that are functions, e.g.
 * x() of tf2::Vector3, are not data members: such a type is converted into a message first, e.g. with tf2::toMsg(). Bit-fields are
 * not supported: toXyz() assigns the members through references.
 */
template <typename T>
concept XyzMembers = internal::HasArithmeticXyzMembers<T> && !internal::HasMemberW<T>;

namespace internal {

//! Rejects the conversion of a tensor that is not a three-dimensional vector or point, one column with an upper index, from or
//! into an object with the members x, y and z: `static_assert(RequireXyzTensor<TensorT_>::value)`. The value is always true.
template <typename TensorT_>
struct RequireXyzTensor {
  static_assert(std::is_same_v<typename TensorT_::IndicesT, Indices<Up>> && Rows<TensorT_>::value == 3 && Cols<TensorT_>::value == 1,
                "fromXyz and toXyz convert three-dimensional vectors and points.");
  static constexpr bool value = true;
};

/**
 * Assigns a value to a data member of an object of another library, e.g. of a message of ROS 2, converted into the type of the
 * member only if their common type is the type of the member (see isConvertedToValueType), like the elements that values are
 * constructed from: e.g. a double into a double member, and a float or an int into a double member, but not a double into a float
 * member, e.g. of geometry_msgs::msg::Point32, which would round it.
 */
template <typename MemberT_, ArithmeticValue ValueT_>
void assignMember(MemberT_& member, const ValueT_ value) {
  static_assert(isConvertedToValueType<ValueT_, MemberT_>,
                "The common type of the value type and the type of the member is not the type of the member, e.g. double values "
                "for a float member.");
  member = static_cast<MemberT_>(value);
}

}  // namespace internal

/**
 * The three-dimensional vector or point TargetT_ of an object with the members x, y and z (see XyzMembers), e.g. a position point
 * of a geometry_msgs::msg::Point or a vector of a geometry_msgs::msg::Vector3 of ROS 2, whose comments state the same distinction
 * of points and vectors: a vector "is always anchored at the origin" and a transform only rotates it
 * (https://github.com/ros2/common_interfaces/blob/rolling/geometry_msgs/msg/Vector3.msg). The members are the components in the
 * coherent units of TargetT_, e.g. metres for a position, which ROS uses (REP 103, https://www.ros.org/reps/rep-0103.html), and
 * are converted like the elements of its constructor, e.g. float into double values, but not double into float values. TargetT_
 * states the coordinate system and the units, which the object does not have: e.g. the frame_id of a stamped message names the
 * coordinate system.
 */
template <AnyTensor TargetT_, XyzMembers XyzT_>
auto fromXyz(const XyzT_& xyz) {
  static_assert(internal::RequireXyzTensor<TargetT_>::value);
  return TargetT_{xyz.x, xyz.y, xyz.z};
}

/**
 * The object XyzT_ with the members x, y and z (see XyzMembers) of the components of a three-dimensional vector or point, the
 * inverse of fromXyz(), e.g. a geometry_msgs::msg::Point of a position point or a geometry_msgs::msg::Vector3 of a vector of ROS
 * 2. XyzT_ is default constructed, so that e.g. a stamped message gets its header separately, and its members are assigned the
 * components, converted only if their common type with the value type is the type of the member (see internal::assignMember()),
 * e.g. not double values into float members.
 */
template <XyzMembers XyzT_, AnyTensor TensorT_>
auto toXyz(const TensorT_& tensor) {
  static_assert(internal::RequireXyzTensor<TensorT_>::value);
  const auto& values = tensor.getValues();
  XyzT_ xyz{};
  internal::assignMember(xyz.x, values.template get<0, 0>());
  internal::assignMember(xyz.y, values.template get<1, 0>());
  internal::assignMember(xyz.z, values.template get<2, 0>());
  return xyz;
}

//! @}

}  // namespace wuzp
