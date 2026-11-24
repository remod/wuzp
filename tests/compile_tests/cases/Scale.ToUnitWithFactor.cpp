// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// toUnit() takes a scale, which names the unit that it checks, not a bare factor (#89).

#include <numbers>

#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Scale.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto degrees = wuzp::toUnit(QuantityD<Angle>{1.0}, 180.0 / std::numbers::pi);
  return 0;
}
