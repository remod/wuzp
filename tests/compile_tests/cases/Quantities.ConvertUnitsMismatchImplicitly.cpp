// wuzp-expect: error
// wuzp-error(compiler=gnu|clang|appleclang): (no viable )?conversion from
// wuzp-error(compiler=msvc): cannot convert from
// wuzp-error(units=wuzp,compiler=gnu): conversion from '.*SiUnit<.*kg<1>, .*m<1>, .*s<-1>.*' to .*SiUnit<.*kg<1>, .*m<1>, .*s<-2>
// wuzp-note(compiler=clang|appleclang): because '([a-z_]+::)*UnitsMatch<

// A mass times a velocity is not a force. Copy initialization does not consider the conversion, so that type traits report it
// as invalid (#70), and fails with the conversion error of the compiler, rather than with "Units do not match." of direct
// initialization (Quantities.ConvertUnitsMismatch). Clang's notes name the failed check, GCC prints none (#90), so its error must
// show the units in a readable form (#93).

#include "wuzp/core/Quantities.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  const QuantityD<Mass> mass{2.0};
  const QuantityD<Velocity> velocity{3.0};
  // Use = instead of {} to trigger implicit conversion.
  [[maybe_unused]] const QuantityD<Force> force = mass * velocity;
  return 0;
}
