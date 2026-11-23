// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-static-assert: Only coherent SI units are supported, e\.g\. m, kg and rad but not km, g or deg: convert quantities in other units with wuzp_mp_units::fromQuantity and toQuantity\.

// wuzp only uses coherent SI units inside, so the mp-units adapter rejects units that are not coherent SI units, e.g. km (#65),
// whose quantities are converted at the boundary instead (#89).

#include "wuzp_mp_units/Unit.hpp"

int main() {
  [[maybe_unused]] constexpr auto size = sizeof(wuzp::Unit<wuzp_mp_units::UnitType<mp_units::si::kilo<mp_units::si::metre>>>);
  return 0;
}
