#pragma once

// Plain structs that mimic the messages of geometry_msgs of ROS 2, for the tests of the conversions of wuzp/core/xyz.hpp and
// wuzp/trafo/xyzw.hpp: wuzp does not depend on ROS 2 (see "Values in and out" in DESIGN.md). Like the messages
// (https://github.com/ros2/common_interfaces/tree/rolling/geometry_msgs/msg), they have public data members with the names of the
// fields, which are default initialized to the default values of the fields, 0 and the w of 1 of Quaternion, and their float64
// fields are doubles, their float32 fields floats. The headers, e.g. the frame_id of a stamped message, are left out.

namespace ros_messages {

// The members have the names of the fields of the messages, without the suffix of members.
// NOLINTBEGIN(readability-identifier-naming)

//! geometry_msgs/msg/Point: "the position of a point in free space".
struct Point {
  double x{0.0};
  double y{0.0};
  double z{0.0};
};

//! geometry_msgs/msg/Point32, with float32 fields.
struct Point32 {
  float x{0.0F};
  float y{0.0F};
  float z{0.0F};
};

//! geometry_msgs/msg/Vector3: "a vector in free space", which "is semantically different than a point".
struct Vector3 {
  double x{0.0};
  double y{0.0};
  double z{0.0};
};

//! geometry_msgs/msg/Quaternion: "an orientation in free space in quaternion form", whose default is the identity (0, 0, 0, 1).
struct Quaternion {
  double x{0.0};
  double y{0.0};
  double z{0.0};
  double w{1.0};
};

//! geometry_msgs/msg/Transform: "the transform between two coordinate frames in free space".
struct Transform {
  Vector3 translation;
  Quaternion rotation;
};

//! geometry_msgs/msg/TransformStamped without its header and child_frame_id: the "translation and rotation in 3-dimensions of
//! child_frame_id from header.frame_id", e.g. of lookupTransform() of tf2_ros.
struct TransformStamped {
  Transform transform;
};

//! geometry_msgs/msg/Twist: "velocity in free space broken into its linear and angular parts".
struct Twist {
  Vector3 linear;
  Vector3 angular;
};

// NOLINTEND(readability-identifier-naming)

}  // namespace ros_messages
