// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-static-assert: fromQuantity converts one quantity: build vectors with fromUnit, or from converted quantities\.

// fromQuantity() converts a single quantity of mp-units, so it would not check the units of the other elements of a vector (#89).

#include <mp-units/systems/si.h>

#include "wuzp/core/Tensor.hpp"
#include "wuzp_mp_units/conversions.hpp"

#include "compile_test_types.hpp"

int main() {
  using Position = wuzp::PositionVector3<ValueMatrix, double, CoordinateSystemA>;
  [[maybe_unused]] const auto position = wuzp_mp_units::fromQuantity<Position>(1.0 * mp_units::si::metre);
  return 0;
}
