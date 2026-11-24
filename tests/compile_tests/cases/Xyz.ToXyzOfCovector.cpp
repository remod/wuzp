// wuzp-expect: error
// wuzp-static-assert: fromXyz and toXyz convert three-dimensional vectors and points\.

// A covector is not a vector: in a Euclidean coordinate system, its transpose is the vector with the same components (#88).

#include "wuzp/core/xyz.hpp"
#include "wuzp/core/Tensor.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  const wuzp::ForceCovector3<ValueMatrix, double, CoordinateSystemA> force{1.0, 2.0, 3.0};
  [[maybe_unused]] const auto message = wuzp::toXyz<ros_messages::Vector3>(force);
  return 0;
}
