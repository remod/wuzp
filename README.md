# Wrong Unit? Zero Points!

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![CI](https://github.com/remod/wuzp/actions/workflows/ci.yml/badge.svg)](https://github.com/remod/wuzp/actions/workflows/ci.yml)
[![Code Coverage](https://codecov.io/gh/remod/wuzp/branch/master/graph/badge.svg?token=FVPNHZKXVX)](https://codecov.io/gh/remod/wuzp)
[![Docs](https://github.com/remod/wuzp/actions/workflows/docs.yml/badge.svg)](https://remod.github.io/wuzp/)

**Documentation: [remod.github.io/wuzp](https://remod.github.io/wuzp/)**

In physics and robotics code, a number means more than its value: a length in metres, a force expressed in the frame of the camera, the position of a point rather than a displacement.
Linear algebra libraries such as [Eigen](https://eigen.tuxfamily.org/) only see `double`s, so code that mixes these up compiles, runs, and computes nonsense.

*wuzp* is a header-only C++20 library that puts units, coordinate systems and points vs. vectors into the types of Eigen and [Blitz++](https://github.com/blitzpp/blitz) matrices.
Eigen or Blitz++ still does the arithmetic, *wuzp* adds the checks.
The name stands for "Wrong Unit? Zero Points!", a quote from my former physics teacher.

With *wuzp*, these mistakes no longer compile:

| Zero points if you | Examples |
| --- | --- |
| **mix up units**<br><img src="docs/figures/mix_up_units.svg" width="162" alt="A mass in kg is not a force in N"> | ❌ `QuantityD<Force> force{mass};`<br>✅ `QuantityD<Force> force{mass * acceleration};` |
| **mix up units within a matrix**, e.g. in a mass matrix `M` with `kg`, `kg m` and `kg m²` entries ([example](https://remod.github.io/wuzp/cookbook/rotating-dumbbell/))<br><img src="docs/figures/mix_up_units_within_matrix.svg" width="162" alt="A mass in kg does not fit into an element in kg m"> | ❌ `M.setQuantity<0, 2>(mass);`<br>✅ `M.setQuantity<0, 2>(mass * length);` |
| **mix up coordinate systems**<br><img src="docs/figures/mix_up_coordinate_systems.svg" width="162" alt="The same components in frames A and B are different arrows"> | ❌ `forceInA + forceInB`<br>✅ `forceInA + X_AB.transform(forceInB)` |
| **mix up points and vectors**<br><img src="docs/figures/mix_up_points_and_vectors.svg" width="162" alt="The midpoint lies between p and q, p + q depends on the origin"> | ❌ `p + q`<br>✅ `p + (q - p) * 0.5` is the midpoint |
| **chain transformations in the wrong order**, in [Drake's monogram notation](https://drake.mit.edu/doxygen_cxx/group__multibody__notation.html)<br><img src="docs/figures/chain_transformations_in_wrong_order.svg" width="162" alt="Like dominoes, AB fits BC but not CB"> | ❌ `X_AB * X_CB`<br>✅ `X_AB * X_BC` is `X_AC` |
| **mix up vectors and covectors**<br><img src="docs/figures/mix_up_vectors_and_covectors.svg" width="162" alt="A row times a column is an inner product, a column times a column is not"> | ❌ `innerProduct(velocity, velocity)`<br>✅ `innerProduct(force.transpose(), velocity)` is the power |
| **mix up the reference points of twists and wrenches** ([spatial vectors](https://remod.github.io/wuzp/concepts/spatial-vectors/))<br><img src="docs/figures/mix_up_reference_points.svg" width="162" alt="Two points of a rotating bar have different velocities"> | ❌ `V_ABp == V_ABq`<br>✅ `V_ABp.shift<Q>(p_PQ) == V_ABq` |

The checks come with the transformations they need: rotations, as matrices, quaternions, angle-axis, rotation vectors or Euler angles, with the manifold operations of [kindr](https://github.com/ANYbotics/kindr), translations and rigid transformations, each active and passive, Lorentz transformations and Jacobians ([transformations](https://remod.github.io/wuzp/concepts/transformations/)).
None of this costs anything at run time: every check happens at compile time, and with Eigen, *wuzp* is as fast as plain Eigen ([benchmarks](benchmarks/README.md)).

*wuzp* converts from and to the points, vectors and quaternions of ROS 2's `geometry_msgs`, without an explicit dependency on ROS 2 ([data in and out](https://remod.github.io/wuzp/data-in-and-out/#ros-2)).
Coordinate systems are compile-time types, so frame names that are only known at run time cannot be checked ([limitations](https://remod.github.io/wuzp/limitations/)).

## Supported

| | Supported |
| --- | --- |
| **Linear algebra** | [![Eigen 3.4, 5](https://img.shields.io/badge/Eigen-3.4%2C%205-blue)](https://eigen.tuxfamily.org/) [![Blitz++ 1.0.2+](https://img.shields.io/badge/Blitz%2B%2B-1.0.2%2B-blue)](https://github.com/blitzpp/blitz) |
| **Units** | ![wuzp units built in](https://img.shields.io/badge/wuzp%20units-built%20in-blue) [![Boost.Units 1.74+](https://img.shields.io/badge/Boost.Units-1.74%2B-blue?logo=boost&logoColor=white)](https://www.boost.org/doc/libs/release/libs/units/) [![mp-units 2.5+](https://img.shields.io/badge/mp--units-2.5%2B-blue)](https://mpusz.github.io/mp-units/) |
| **Compilers** | ![GCC 11–15](https://img.shields.io/badge/GCC-11%E2%80%9315-blue?logo=gnu&logoColor=white) ![Clang 14–21](https://img.shields.io/badge/Clang-14%E2%80%9321-blue?logo=llvm&logoColor=white) ![Apple Clang](https://img.shields.io/badge/Apple%20Clang-blue?logo=apple&logoColor=white) ![MSVC best effort](https://img.shields.io/badge/MSVC-best%20effort-blue) |
| **Platforms** | ![Linux](https://img.shields.io/badge/Linux-blue?logo=linux&logoColor=white) ![macOS](https://img.shields.io/badge/macOS-blue?logo=apple&logoColor=white) ![Windows](https://img.shields.io/badge/Windows-blue) |
| **Build** | ![C++ 20](https://img.shields.io/badge/C%2B%2B-20-blue?logo=cplusplus&logoColor=white) ![CMake 3.22+](https://img.shields.io/badge/CMake-3.22%2B-blue?logo=cmake&logoColor=white) ![header-only](https://img.shields.io/badge/header--only-blue) |

CI tests every combination of the backends on Linux with the oldest and the newest supported compilers and libraries (GCC 11 and 15, Clang 14 and 21), on macOS with Apple Clang and on Windows with MSVC; mp-units only on Linux, with GCC 15 and Clang 21 ([backends](https://remod.github.io/wuzp/backends/)).

## Examples

Three examples of increasing complexity, which CI compiles and runs: units, then coordinate systems, points and vectors, then a matrix with mixed units.

### 1. Units

<!-- examples/quantity.cpp -->
```cpp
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
```

### 2. Coordinate systems, points and vectors

<!-- examples/camera.cpp -->
```cpp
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
```

### 3. Matrices with mixed units

<!-- examples/cart_pole.cpp -->
```cpp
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
using Jacobian = wuzp::Jacobian<2, 2, ValueMatrix, double, Q, P, Dimensionless, LengthPerAngle, Dimensionless, LengthPerAngle>;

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
```

More in the [examples](examples/), the [cookbook](https://remod.github.io/wuzp/cookbook/rigid-body-kinematics/) and the [unit tests](tests/src/).

## Installation

*wuzp* is header-only and needs a C++20 compiler, CMake 3.22 or newer, and a value matrix library installed first, e.g. Eigen 3.4 or 5, which FetchContent does not fetch: the [quickstart](https://remod.github.io/wuzp/quickstart/) has the commands for apt, Homebrew and vcpkg, and a complete project that CI builds on a plain Ubuntu.
With CMake's FetchContent, in your `CMakeLists.txt`:

```cmake
include(FetchContent)
FetchContent_Declare(wuzp GIT_REPOSITORY https://github.com/remod/wuzp.git GIT_TAG v1.1.0)
set(WUZP_WITH_EIGEN ON)  # Fail if Eigen is missing, instead of leaving out wuzp::eigen.
FetchContent_MakeAvailable(wuzp)
target_link_libraries(my_target PRIVATE wuzp::wuzp wuzp::eigen)
```

Or install it, `git clone --branch v1.1.0 https://github.com/remod/wuzp.git && cmake -S wuzp -B wuzp/build && sudo cmake --install wuzp/build`, and use `find_package(wuzp CONFIG REQUIRED COMPONENTS eigen)`.
Each backend is an optional component, e.g. `wuzp::eigen` ([backends](https://remod.github.io/wuzp/backends/)).

## Documentation

* [Quickstart](https://remod.github.io/wuzp/quickstart/), [concepts](https://remod.github.io/wuzp/concepts/units/), [backends](https://remod.github.io/wuzp/backends/), [data in and out](https://remod.github.io/wuzp/data-in-and-out/), [cookbook](https://remod.github.io/wuzp/cookbook/rigid-body-kinematics/), [conventions](https://remod.github.io/wuzp/conventions/), [comparison with mp-units and Boost.Units](https://remod.github.io/wuzp/comparison/), [limitations](https://remod.github.io/wuzp/limitations/) and the [API reference](https://remod.github.io/wuzp/api/).
* [DESIGN.md](DESIGN.md): the design decisions, with the sources of the conventions and a review of the mathematical and physical soundness.
* [CHANGELOG.md](CHANGELOG.md): the changes of each release.

## Contributing

Contributions are welcome! [CONTRIBUTING.md](CONTRIBUTING.md) describes the development environment, the tests and the CI, and how to write a backend.

*wuzp* is licensed under the [MIT License](LICENSE.md).

I started this project on March 22, 2021, without AI.
Thanks to AI, I managed to finish and release it.
