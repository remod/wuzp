// wuzp-expect: error
// wuzp-static-assert: Units do not match: every element must have the coherent unit of the scale, e\.g\. an angle for degrees\.

// A scale converts values that all have its unit: a length and a time cannot both be converted into millimetres (#89).

#include "wuzp/core/Scale.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/TypeMatrix.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  const wuzp::Quantities<ValueMatrix<double, 2, 1>, wuzp::TypeMatrix<2, 1, Length, Time>> lengthAndTime{1.0, 2.0};
  [[maybe_unused]] const auto values = wuzp::toUnit(lengthAndTime, wuzp::scales::millimetre);
  return 0;
}
