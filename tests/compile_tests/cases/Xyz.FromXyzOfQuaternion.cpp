// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)
// wuzp-note(compiler=clang|appleclang): because 'ros_messages::Quaternion' does not satisfy 'XyzMembers'

// A quaternion has the members x, y and z too, but its w makes it an orientation, e.g. that of a pose, rather than a vector, e.g.
// its position (#88).

#include "wuzp/core/xyz.hpp"
#include "wuzp/core/Tensor.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  using Position = wuzp::PositionVector3<ValueMatrix, double, CoordinateSystemA>;
  [[maybe_unused]] const auto position = wuzp::fromXyz<Position>(ros_messages::Quaternion{});
  return 0;
}
