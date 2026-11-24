// wuzp-expect: error
// wuzp-static-assert: A pointer or a C array is not a matrix of the value matrix backend, e\.g\. Eigen would read it column by column: pass its elements row by row, or map it, e\.g\. with Eigen::Map\.
// wuzp-first-error

// A C array decays into a pointer to its elements, which is not a matrix either (#88).

#include "wuzp/core/Tensor.hpp"

#include "compile_test_types.hpp"

int main() {
  const double components[3] = {1.0, 2.0, 3.0};  // NOLINT(modernize-avoid-c-arrays)
  [[maybe_unused]] const wuzp::PositionVector3<ValueMatrix, double, CoordinateSystemA> position{components};
  return 0;
}
