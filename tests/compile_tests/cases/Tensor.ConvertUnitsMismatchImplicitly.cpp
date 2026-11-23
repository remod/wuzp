// wuzp-expect: error
// wuzp-error(compiler=gnu|clang|appleclang): (no viable )?conversion from
// wuzp-error(compiler=msvc): cannot convert from
// wuzp-note(compiler=clang|appleclang): because '([a-z_]+::)*UnitsMatch<

// A mass times a velocity is not a force. Invalid conversions are not implicit, so that type traits such as std::is_convertible
// report them as invalid (#70): copy initialization, like in the examples, fails with the conversion error of the compiler
// rather than with "Units do not match." of direct initialization (Tensor.ConvertUnitsMismatch). Clang's notes name the failed
// check, GCC prints none (#90).

#include "wuzp/core/Tensor.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"
#include "coordinate_systems.hpp"

int main() {
  const QuantityD<Mass> mass{2.0};
  const wuzp::VelocityVector3<ValueMatrix, double, CoordinateSystemA> velocity{1.0, 2.0, 3.0};
  // Use = instead of {} to trigger implicit conversion.
  [[maybe_unused]] const wuzp::ForceVector3<ValueMatrix, double, CoordinateSystemA> force = mass * velocity;
  return 0;
}
