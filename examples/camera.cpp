// Coordinate systems, points and vectors: a camera sees a ball, and the robot predicts where the ball will be in the world
// 0.1 s later.

#include <iostream>

#include <wuzp/wuzp.hpp>
#include <wuzp_eigen/ValueMatrix.hpp>
#include <wuzp_units/Unit.hpp>

using wuzp_eigen::ValueMatrix;

// Coordinate systems are types, which cost nothing at run time.
struct World {};
struct Camera {};
using W = wuzp::CoordinateSystem<World>;
using C = wuzp::CoordinateSystem<Camera>;

template <typename Frame>
using Position = wuzp::PositionPoint3<ValueMatrix, double, Frame>;  // A point, in m.
template <typename Frame>
using Velocity = wuzp::VelocityVector3<ValueMatrix, double, Frame>;                        // A vector, in m/s.
using Duration = wuzp_eigen::QuantityD<wuzp_units::Time>;                                  // In s.
using CameraToWorld = wuzp::PassiveProperRigidTransformation3<ValueMatrix, double, C, W>;  // X_WC in Drake's notation.

int main() {
  // The camera is 1.5 m above the origin of the world, turned by 90 degrees around z.
  const CameraToWorld X_WC{CameraToWorld::Rotation{0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0},
                           CameraToWorld::Translation{0.0, 0.0, 1.5}};

  // A ball, as the camera sees it.
  const Position<C> p_C{2.0, 0.5, -1.0};
  const Velocity<C> v_C{-1.0, 0.0, 0.5};
  const Duration dt{0.1};

  const Position<W> p_W = X_WC.transform(p_C);  // A point is rotated and translated,
  const Velocity<W> v_W = X_WC.transform(v_C);  // a vector only rotated.
  const Position<W> next = p_W + v_W * dt;      // m + m/s * s is m.

  // p_W + v_W            // Error: Units do not match.
  // p_W + v_C * dt       // Error: Coordinate systems do not match.
  // p_W + next           // Error: Two absolute objects cannot be summed.
  // X_WC.transform(v_W)  // Error: Coordinate systems do not match.
  // X_WC * X_WC          // Error: Adjacent frames do not match.
  std::cout << next << std::endl;  // -0.5, 1.9 and 0.55 in a column.
  return 0;
}
