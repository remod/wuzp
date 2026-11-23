// wuzp-expect: error
// wuzp-static-assert: Units do not match: every element must have the coherent unit of the scale, e\.g\. an angle for degrees\.

// A value in degrees is an angle, not a length (#89).

#include "wuzp/core/Scale.hpp"
#include "wuzp/core/Quantities.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto length = wuzp::fromUnit<QuantityD<Length>>(90.0, wuzp::scales::degree);
  return 0;
}
