// wuzp-expect: error
// wuzp-requires: units=boost
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)

// fromQuantity() converts quantities of Boost.Units, i.e. differences. A quantity of an absolute<> unit with an offset, e.g. a
// temperature of 20 degrees Celsius, is not a difference from the origin that the target means, e.g. absolute zero, so it is
// rejected (#89).

#include <boost/units/absolute.hpp>
#include <boost/units/systems/si/temperature.hpp>
#include <boost/units/systems/temperature/celsius.hpp>

#include "wuzp/core/Quantities.hpp"
#include "wuzp_boost/conversions.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

int main() {
  using Temperature = wuzp::Quantity<ValueMatrix<double, 1, 1>, wuzp::Unit<boost::units::si::temperature>>;
  [[maybe_unused]] const auto temperature =
      wuzp_boost::fromQuantity<Temperature>(20.0 * boost::units::absolute<boost::units::celsius::temperature>());
  return 0;
}
