// wuzp-expect: error
// wuzp-static-assert: A pointer or a C array is not a matrix of the value matrix backend, e\.g\. Eigen would read it column by column: pass its elements row by row, or map it, e\.g\. with Eigen::Map\.
// wuzp-first-error

// A pointer to the elements of a matrix, e.g. of a row-major array, is not a matrix: Eigen's arrays would read it column by
// column, which gives the transpose of a rotation, and as far as the matrix reaches, also beyond a buffer that is too short (#88).

#include <array>

#include "wuzp/trafo/PassiveSpatialRotation.hpp"

#include "compile_test_types.hpp"

int main() {
  const std::array<double, 9> rowMajor{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
  [[maybe_unused]] const wuzp::PassiveSpatialRotation3<ValueMatrix, double, CoordinateSystemA, CoordinateSystemB> rotation{rowMajor.data()};
  return 0;
}
