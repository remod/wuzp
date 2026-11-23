// wuzp-expect: error
// wuzp-static-assert: Units do not match\.
// wuzp-first-error

// A mass times a velocity is not a force, not even explicitly. Direct initialization explains why the conversion fails, with the
// check of the quantities, as the first error, while copy initialization does not consider it (Tensor.ConvertUnitsMismatchImplicitly,
// #90).

#include "wuzp/core/Tensor.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"
#include "coordinate_systems.hpp"

int main() {
  const QuantityD<Mass> mass{2.0};
  const wuzp::VelocityVector3<ValueMatrix, double, CoordinateSystemA> velocity{1.0, 2.0, 3.0};
  [[maybe_unused]] const wuzp::ForceVector3<ValueMatrix, double, CoordinateSystemA> force{mass * velocity};
  return 0;
}
