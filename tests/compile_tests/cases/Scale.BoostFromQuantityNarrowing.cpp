// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-static-assert: The common type of the element and the value type is not the value type, e\.g\. a double element with int values\.

// A quantity of double values does not convert into float values, which would round it, like the constructors reject a double
// element for float values (#89).

#include <boost/units/systems/si.hpp>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_boost/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto length = wuzp_boost::fromQuantity<QuantityF<Length>>(1.0 * boost::units::si::meters);
  return 0;
}
