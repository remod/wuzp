// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)
// wuzp-note(compiler=clang|appleclang): because 'ros_messages::Point' does not satisfy 'XyzwMembers'

// A rotation is built from a quaternion, with the members x, y, z and w, not from a point (#88).

#include "wuzp/trafo/xyzw.hpp"
#include "wuzp/trafo/PassiveSpatialRotation.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  using Rotation = wuzp::PassiveSpatialRotation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB>;
  [[maybe_unused]] const auto rotation = wuzp::fromXyzw<Rotation>(ros_messages::Point{});
  return 0;
}
