// wuzp-expect: error
// wuzp-static-assert: Conversions between units need floating-point values: their factors are not integers in general\.

// 1500 mm are 1.5 m, which integer values would truncate to 1 m (#89).

#include "wuzp/core/Scale.hpp"
#include "wuzp/core/Quantities.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto length = wuzp::fromUnit<QuantityI<Length>>(1500, wuzp::scales::millimetre);
  return 0;
}
