// wuzp-expect: error
// wuzp-error: constraints?( are)? (failure|not satisfied)

// The values of a linear transformation come from a value matrix backend, given as its ValueMatrix, not as the matrices of
// its linear algebra library.

#include "wuzp/trafo/ActiveLinearTransformation.hpp"

#include "compile_test_types.hpp"

int main() {
  [[maybe_unused]] constexpr auto size =
      sizeof(wuzp::ActiveLinearTransformation<3, 3, NotAValueMatrixBackend, double, CoordinateSystemA, Dimensionless>);
  return 0;
}
