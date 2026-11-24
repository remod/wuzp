// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)
// wuzp-note(compiler=clang|appleclang): because '([a-z_]+::)*PassiveProperRigidTransformationTemplate<.*>' does not satisfy 'AnyRotation'

// A proper rigid transformation has a quaternion only through its rotation, getRotation() (#88).

#include "wuzp/trafo/xyzw.hpp"
#include "wuzp/trafo/PassiveProperRigidTransformation.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  const wuzp::PassiveProperRigidTransformation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB> transformation{};
  [[maybe_unused]] const auto message = wuzp::toXyzw<ros_messages::Quaternion>(transformation);
  return 0;
}
