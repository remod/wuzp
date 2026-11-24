// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// fromQuantity() builds quantities or a tensor, which have units, not values without a unit (#89).

#include <boost/units/systems/si.hpp>

#include "wuzp_boost/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto values = wuzp_boost::fromQuantity<ValueMatrix<double, 1, 1>>(1.0 * boost::units::si::meters);
  return 0;
}
