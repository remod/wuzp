// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-error: no matching (member |overloaded )?function

// fromQuantity() converts quantities of mp-units, i.e. differences. A quantity point in a unit with an offset, e.g. a temperature
// of 20 degrees Celsius, is not a difference from the origin that the target means, e.g. absolute zero, so it is rejected (#89).

#include <mp-units/systems/si.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_mp_units/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  using Temperature = wuzp::Quantity<ValueMatrix<double, 1, 1>, wuzp::Unit<wuzp_mp_units::UnitType<mp_units::si::kelvin>>>;
  [[maybe_unused]] const auto temperature = wuzp_mp_units::fromQuantity<Temperature>(mp_units::point<mp_units::si::degree_Celsius>(20.0));
  return 0;
}
