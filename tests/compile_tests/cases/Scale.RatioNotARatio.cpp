// wuzp-expect: error
// wuzp-error: constraints?( are)? (failure|not satisfied)

// The rational part of the factor of a scale is a std::ratio, e.g. std::milli, not a floating-point type (#89).

#include "wuzp/core/Scale.hpp"

int main() {
  [[maybe_unused]] constexpr auto size = sizeof(wuzp::Scale<wuzp::scales::LengthOf, double>);
  return 0;
}
