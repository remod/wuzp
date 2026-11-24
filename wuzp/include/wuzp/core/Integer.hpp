#pragma once

#include "wuzp/core/Rational.hpp"

namespace wuzp {

//! The integer ValueV_ as a Rational, so that the traits of rationals apply to it, e.g. the exponent of pow<Integer<2>>(length).
//! \ingroup quantities_and_units
template <int ValueV_>
using Integer = Rational<ValueV_, 1>;

}  // namespace wuzp
