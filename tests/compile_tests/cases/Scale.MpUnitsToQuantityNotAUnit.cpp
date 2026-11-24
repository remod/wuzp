// wuzp-expect: error
// wuzp-requires: units=mp_units
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// toQuantity() takes a unit of mp-units, not a factor (#89).

#include "wuzp/core/Quantities.hpp"
#include "wuzp_mp_units/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  [[maybe_unused]] const auto minutes = wuzp_mp_units::toQuantity(QuantityD<Time>{120.0}, 60.0);
  return 0;
}
