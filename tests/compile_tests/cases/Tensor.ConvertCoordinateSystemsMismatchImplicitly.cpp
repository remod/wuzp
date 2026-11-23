// wuzp-expect: error
// wuzp-error(compiler=gnu|clang|appleclang): (no viable )?conversion from
// wuzp-error(compiler=msvc): cannot convert from
// wuzp-note(compiler=clang|appleclang): because '([a-z_]+::)*CoordinateSystemsMatch<

// A vector in one coordinate system is not a vector in another one. Copy initialization does not consider the conversion, so that
// overloads for different coordinate systems are not ambiguous (#70), and fails with the conversion error of the compiler, rather
// than with "Coordinate systems do not match." of direct initialization (Tensor.ConvertCoordinateSystemsMismatch). Clang's notes
// name the failed check, GCC prints none (#90).

#include "compile_test_types.hpp"

int main() {
  // Use = instead of {} to trigger implicit conversion.
  [[maybe_unused]] const TestTensor<Indices<Up>, wuzp::Relative, CoordinateSystemB> tensor = TestTensor<Indices<Up>>::zero();
  return 0;
}
