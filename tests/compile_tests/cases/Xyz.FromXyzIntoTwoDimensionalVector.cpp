// wuzp-expect: error
// wuzp-static-assert: fromXyz and toXyz convert three-dimensional vectors and points\.

// An object with the members x, y and z has three components, which a two-dimensional vector does not (#88).

#include "wuzp/core/xyz.hpp"
#include "wuzp/core/Tensor.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  using Position = wuzp::PositionVector2<ValueMatrix, double, CoordinateSystemA>;
  [[maybe_unused]] const auto position = wuzp::fromXyz<Position>(ros_messages::Point{});
  return 0;
}
