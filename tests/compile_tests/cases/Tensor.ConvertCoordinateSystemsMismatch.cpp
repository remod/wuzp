// wuzp-expect: error
// wuzp-static-assert: Coordinate systems do not match\.
// wuzp-first-error

// A vector in one coordinate system is not a vector in another one, not even explicitly. Direct initialization explains why the
// conversion fails, while copy initialization does not consider it (Tensor.ConvertCoordinateSystemsMismatchImplicitly).

#include "compile_test_types.hpp"

int main() {
  [[maybe_unused]] const TestTensor<Indices<Up>, wuzp::Relative, CoordinateSystemB> tensor{TestTensor<Indices<Up>>::zero()};
  return 0;
}
