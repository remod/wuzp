// wuzp-expect: error
// wuzp-static-assert: The pullback by a Jacobian maps covectors and tensors with two lower indices from To to From\. Use transform\(\) for vectors and tensors with two upper indices, which it pushes forward from From to To, and pull back a force vector, a covector written as a vector, as its transpose if To is Euclidean: jacobian\.pullback\(force\.transpose\(\)\)\.
// wuzp-first-error

// A force is a covector, but a ForceVector writes it as a vector, which the pullback rejects like other vectors. The message
// names the fix, the pullback of its transpose, a covector, which the Euclidean metric of To allows (#90).

#include "wuzp/trafo/Jacobian.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"
#include "coordinate_systems.hpp"

using namespace wuzp;  // NOLINT

using JacobianBA = Jacobian<2, 2, ValueMatrix, double, CoordinateSystemA, CoordinateSystemB, Dimensionless>;

int main() {
  const JacobianBA jacobian{0.0, -1.0, 1.0, 0.0};
  const ForceVector2<ValueMatrix, double, CoordinateSystemB> force{1.0, 2.0};
  [[maybe_unused]] const auto result = jacobian.pullback(force);
  return 0;
}
