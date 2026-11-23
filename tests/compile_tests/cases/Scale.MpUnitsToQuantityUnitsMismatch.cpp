// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-static-assert: Units do not match: mp-units cannot convert the quantity into the unit\.

// mp-units converts a time into any unit of time, but not into metres (#89).

#include <mp-units/systems/si.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_mp_units/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto length = wuzp_mp_units::toQuantity(QuantityD<Time>{1.0}, mp_units::si::metre);
  return 0;
}
