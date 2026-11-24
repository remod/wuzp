// wuzp-expect: error
// wuzp-static-assert: The common type of the value type and the type of the member is not the type of the member, e\.g\. double values for a float member\.

// The members of a geometry_msgs::msg::Point32 are floats, which would round the double values of a point (#88).

#include "wuzp/core/xyz.hpp"
#include "wuzp/core/Tensor.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  const wuzp::PositionPoint3<ValueMatrix, double, CoordinateSystemA> point{1.0, 2.0, 3.0};
  [[maybe_unused]] const auto message = wuzp::toXyz<ros_messages::Point32>(point);
  return 0;
}
