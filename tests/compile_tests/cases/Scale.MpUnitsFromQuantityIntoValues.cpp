// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// fromQuantity() builds quantities or a tensor, which have units, not values without a unit (#89).

#include <mp-units/systems/si.h>

#include "wuzp_mp_units/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto values = wuzp_mp_units::fromQuantity<ValueMatrix<double, 1, 1>>(1.0 * mp_units::si::metre);
  return 0;
}
