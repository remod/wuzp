// Units: every quantity has a unit, and every element of a vector or a matrix has its own, which wuzp checks at compile time.

#include <iostream>

#include <wuzp/wuzp.hpp>
#include <wuzp_eigen/ValueMatrix.hpp>
#include <wuzp_units/Unit.hpp>

using wuzp_eigen::QuantityD;
using wuzp_units::Acceleration;
using wuzp_units::Force;
using wuzp_units::Mass;

struct World {};
using W = wuzp::CoordinateSystem<World>;
using AccelerationInW = wuzp::AccelerationVector3<wuzp_eigen::ValueMatrix, double, W>;  // In m/s^2.
using ForceInW = wuzp::ForceVector3<wuzp_eigen::ValueMatrix, double, W>;                // In N.

int main() {
  const QuantityD<Mass> mass{2.0};  // In kg.
  const QuantityD<Acceleration> acceleration{3.0};
  const QuantityD<Force> force = mass * acceleration;  // kg * m/s^2 is N.

  const AccelerationInW gravity{0.0, 0.0, -9.81};
  const ForceInW weight = mass * gravity;

  // QuantityD<Force>{mass}  // Error: Units do not match.
  // mass + acceleration     // Error: Units do not match.
  // ForceInW{gravity}       // Error: Units do not match.
  std::cout << force << "\n" << weight << std::endl;  // 6, then 0, 0 and -19.62 in a column.
  return 0;
}
