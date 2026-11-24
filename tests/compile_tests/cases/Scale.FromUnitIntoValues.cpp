// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// fromUnit() builds quantities or a tensor, which have units, not values without a unit (#89).

#include "wuzp/core/Scale.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto values = wuzp::fromUnit<ValueMatrix<double, 1, 1>>(90.0, wuzp::scales::degree);
  return 0;
}
