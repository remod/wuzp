// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-static-assert: Units do not match: the dimension of the unit of Boost\.Units is not that of the quantity, where angles are dimensionless\.

// Boost.Units converts a time into any unit of time, but not into metres (#89).

#include <boost/units/systems/si.hpp>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_boost/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto length = wuzp_boost::toQuantity(QuantityD<Time>{1.0}, boost::units::si::meters);
  return 0;
}
