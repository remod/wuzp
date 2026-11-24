#pragma once

#include "wuzp/core/TypeMatrix.hpp"

namespace wuzp {

//! A 1x1 TypeMatrix of the type TypeT_, like TypeScalar.
//! \ingroup quantities_and_units
template <typename TypeT_>
using Type = TypeMatrix<1, 1, TypeT_>;

}  // namespace wuzp
