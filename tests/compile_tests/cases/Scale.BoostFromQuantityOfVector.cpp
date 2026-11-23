// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-static-assert: fromQuantity converts one quantity: build vectors with fromUnit, or from converted quantities\.

// fromQuantity() converts a single quantity of Boost.Units, so it would not check the units of the other elements of a vector
// (#89).

#include <boost/units/systems/si.hpp>

#include "wuzp/core/Tensor.hpp"
#include "wuzp_boost/conversions.hpp"

#include "compile_test_types.hpp"

int main() {
  using Position = wuzp::PositionVector3<ValueMatrix, double, CoordinateSystemA>;
  [[maybe_unused]] const auto position = wuzp_boost::fromQuantity<Position>(1.0 * boost::units::si::meters);
  return 0;
}
