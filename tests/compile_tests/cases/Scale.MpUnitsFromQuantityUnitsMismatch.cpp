// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-static-assert: Units do not match: mp-units cannot convert the quantity into the unit of the target\.

// mp-units converts a length in any unit into a length, but not into a time (#89).

#include <mp-units/systems/si.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_mp_units/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto time = wuzp_mp_units::fromQuantity<QuantityD<Time>>(1.0 * mp_units::si::metre);
  return 0;
}
