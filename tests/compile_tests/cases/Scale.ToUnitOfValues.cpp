// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// toUnit() converts quantities or a tensor, whose units it checks, not values without a unit (#89).

#include "wuzp/core/Scale.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto values = wuzp::toUnit(ValueMatrix<double, 1, 1>{1.0}, wuzp::scales::degree);
  return 0;
}
