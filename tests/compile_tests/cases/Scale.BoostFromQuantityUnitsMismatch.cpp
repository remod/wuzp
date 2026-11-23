// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-static-assert: Units do not match: the dimension of the quantity of Boost\.Units is not that of the target, where angles are dimensionless\.

// Boost.Units converts a length in any unit into metres, but a length is not a time (#89).

#include <boost/units/systems/si.hpp>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_boost/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto time = wuzp_boost::fromQuantity<QuantityD<Time>>(1.0 * boost::units::si::meters);
  return 0;
}
