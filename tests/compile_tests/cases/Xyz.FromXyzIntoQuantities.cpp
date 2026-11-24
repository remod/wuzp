// wuzp-expect: error
// wuzp-error: no matching (member |overloaded )?function
// wuzp-note: constraints?( are)? (failure|not satisfied)
// wuzp-note(compiler=clang|appleclang): because '([a-z_]+::)*Quantities<.*>' does not satisfy 'AnyTensor'

// fromXyz() builds a vector or a point, which has a coordinate system, not quantities without one (#88).

#include "wuzp/core/xyz.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/TypeMatrix.hpp"

#include "compile_test_types.hpp"
#include "ros_messages.hpp"

int main() {
  using Lengths = wuzp::Quantities<ValueMatrix<double, 3, 1>, wuzp::TypeMatrix<3, 1, Length>>;
  [[maybe_unused]] const auto lengths = wuzp::fromXyz<Lengths>(ros_messages::Point{});
  return 0;
}
