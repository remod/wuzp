// Matrices with mixed units: the mass matrix of a cart-pole, a cart on a rail with a pendulum, in its generalized coordinates
// q = (x, phi), a length and an angle.

#include <iostream>

#include <wuzp/wuzp.hpp>
#include <wuzp_eigen/ValueMatrix.hpp>
#include <wuzp_units/Unit.hpp>

using wuzp_eigen::QuantityD;
using wuzp_eigen::ValueMatrix;
using wuzp_units::Angle;
using wuzp_units::AngularVelocity;
using wuzp_units::Dimensionless;
using wuzp_units::Energy;
using wuzp_units::Length;
using wuzp_units::Mass;
using wuzp_units::Velocity;

struct Generalized {};
using Q = wuzp::CoordinateSystem<Generalized>;  // q = (x, phi).
struct Cartesian {};
using P = wuzp::CoordinateSystem<Cartesian>;  // The position (x_p, y_p) of the mass of the pendulum.

using LengthPerAngle = wuzp::Division<Length, Angle>::type;
using MassLength = wuzp::Product<Mass, LengthPerAngle>::type;
using MassLength2 = wuzp::Product<MassLength, LengthPerAngle>::type;
template <typename Units, typename CoordinateSystem>
using MassMatrixIn = wuzp::Tensor<wuzp::Indices<wuzp::Down, wuzp::Down>, wuzp::Quantities<ValueMatrix<double, 2, 2>, Units>,
                                  CoordinateSystem, wuzp::Relative>;
using MassMatrix = MassMatrixIn<wuzp::TypeMatrix<2, 2, Mass, MassLength, MassLength, MassLength2>, Q>;
using CartesianMassMatrix = MassMatrixIn<wuzp::TypeMatrix<2, 2, Mass>, P>;
using Velocities = wuzp::Vector<wuzp::Quantities<ValueMatrix<double, 2, 1>, wuzp::TypeMatrix<2, 1, Velocity, AngularVelocity>>, Q>;
using Jacobian = wuzp::Jacobian<ValueMatrix, double, Q, P, 2, 2, Dimensionless, LengthPerAngle, Dimensionless, LengthPerAngle>;

int main() {
  const QuantityD<Mass> cartMass{1.0};
  const QuantityD<Mass> pendulumMass{0.5};
  const QuantityD<Mass> noMass{0.0};
  const QuantityD<Length> length{0.8};
  const QuantityD<Angle> angle{0.3};
  const Velocities qDot{0.2, 1.5};  // In m/s and rad/s.

  // The mass of the pendulum is at (x + l sin(phi), -l cos(phi)), so the Jacobian d(x_p, y_p) / d(x, phi) is in 1 and m/rad.
  const QuantityD<Dimensionless> one{1.0};
  const QuantityD<Dimensionless> zero{0.0};
  const Jacobian jacobian{one, length * cos(angle), zero, length * sin(angle)};

  // The mass matrix is the pullback J^T M J of the Cartesian one of the pendulum, in kg, kg m/rad and kg m^2/rad^2, plus the cart.
  const CartesianMassMatrix pendulum{pendulumMass, noMass, noMass, pendulumMass};
  MassMatrix massMatrix = jacobian.pullback(pendulum);
  massMatrix.setQuantity<0, 0>(massMatrix.getQuantity<0, 0>() + cartMass);

  // The kinetic energy q'^T M q' / 2.
  const QuantityD<Energy> energy{0.5 * innerProduct(innerProduct(massMatrix, qDot), qDot).getQuantity()};

  // massMatrix.setQuantity<0, 1>(cartMass)  // Error: Units do not match.
  // innerProduct(massMatrix, massMatrix)    // Error: An inner product contracts an upper with a lower index, ...
  // jacobian.transform(massMatrix)          // Error: A Jacobian pushes forward vectors and tensors with two upper indices. ...
  std::cout << massMatrix << "\n" << energy << std::endl;  // The rows 1.5 0.382 and 0.382 0.32, then 0.50464.
  return 0;
}
