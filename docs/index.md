# Wrong Unit? Zero Points!

In physics and robotics code, a number means more than its value: a length in metres, a force expressed in the frame of the camera, the position of a point rather than a displacement.
Linear algebra libraries such as [Eigen](https://eigen.tuxfamily.org/) only see `double`s, so code that mixes these up compiles, runs, and computes nonsense.

*wuzp* is a header-only C++20 library that puts units, coordinate systems and points vs. vectors into the types of Eigen and [Blitz++](https://github.com/blitzpp/blitz) matrices.
Eigen or Blitz++ still does the arithmetic, *wuzp* adds the checks.
The name stands for "Wrong Unit? Zero Points!", a quote from my former physics teacher.

With *wuzp*, these mistakes no longer compile:

| Zero points if you | Examples |
| --- | --- |
| **mix up units**<br>![A mass in kg is not a force in N](figures/mix_up_units.svg){ width="162" } | ❌ `QuantityD<Force> force{mass};`<br>✅ `QuantityD<Force> force{mass * acceleration};` |
| **mix up units within a matrix**, e.g. in a mass matrix `M` with `kg`, `kg m` and `kg m²` entries ([example](cookbook/rotating-dumbbell.md))<br>![A mass in kg does not fit into an element in kg m](figures/mix_up_units_within_matrix.svg){ width="162" } | ❌ `M.setQuantity<0, 2>(mass);`<br>✅ `M.setQuantity<0, 2>(mass * length);` |
| **mix up coordinate systems**<br>![The same components in frames A and B are different arrows](figures/mix_up_coordinate_systems.svg){ width="162" } | ❌ `forceInA + forceInB`<br>✅ `forceInA + X_AB.transform(forceInB)` |
| **mix up points and vectors**<br>![The midpoint lies between p and q, p + q depends on the origin](figures/mix_up_points_and_vectors.svg){ width="162" } | ❌ `p + q`<br>✅ `p + (q - p) * 0.5` is the midpoint |
| **chain transformations in the wrong order**, in [Drake's monogram notation](https://drake.mit.edu/doxygen_cxx/group__multibody__notation.html)<br>![Like dominoes, AB fits BC but not CB](figures/chain_transformations_in_wrong_order.svg){ width="162" } | ❌ `X_AB * X_CB`<br>✅ `X_AB * X_BC` is `X_AC` |
| **mix up vectors and covectors**<br>![A row times a column is an inner product, a column times a column is not](figures/mix_up_vectors_and_covectors.svg){ width="162" } | ❌ `innerProduct(velocity, velocity)`<br>✅ `innerProduct(force.transpose(), velocity)` is the power |
| **mix up the reference points of twists and wrenches** ([spatial vectors](concepts/spatial-vectors.md))<br>![Two points of a rotating bar have different velocities](figures/mix_up_reference_points.svg){ width="162" } | ❌ `V_ABp == V_ABq`<br>✅ `V_ABp.shift<Q>(p_PQ) == V_ABq` |

The checks come with the transformations they need: rotations, as matrices, quaternions, angle-axis, rotation vectors or Euler angles, with the manifold operations of [kindr](https://github.com/ANYbotics/kindr), translations and rigid transformations, each active and passive, Lorentz transformations and Jacobians ([transformations](concepts/transformations.md)).
None of this costs anything at run time: every check happens at compile time, and with Eigen, *wuzp* is as fast as plain Eigen ([benchmarks](https://github.com/remod/wuzp/blob/master/benchmarks/README.md)).

*wuzp* converts from and to the points, vectors and quaternions of ROS 2's `geometry_msgs`, without an explicit dependency on ROS 2 ([data in and out](data-in-and-out.md#ros-2)).
Coordinate systems are compile-time types, so frame names that are only known at run time cannot be checked ([limitations](limitations.md)).

## Supported

| | Supported |
| --- | --- |
| **Linear algebra** | [![Eigen 3.4, 5](https://img.shields.io/badge/Eigen-3.4%2C%205-blue)](https://eigen.tuxfamily.org/) [![Blitz++ 1.0.2+](https://img.shields.io/badge/Blitz%2B%2B-1.0.2%2B-blue)](https://github.com/blitzpp/blitz) |
| **Units** | ![wuzp units built in](https://img.shields.io/badge/wuzp%20units-built%20in-blue) [![Boost.Units 1.74+](https://img.shields.io/badge/Boost.Units-1.74%2B-blue?logo=boost&logoColor=white)](https://www.boost.org/doc/libs/release/libs/units/) [![mp-units 2.5+](https://img.shields.io/badge/mp--units-2.5%2B-blue)](https://mpusz.github.io/mp-units/) |
| **Compilers** | ![GCC 11–15](https://img.shields.io/badge/GCC-11%E2%80%9315-blue?logo=gnu&logoColor=white) ![Clang 14–21](https://img.shields.io/badge/Clang-14%E2%80%9321-blue?logo=llvm&logoColor=white) ![Apple Clang](https://img.shields.io/badge/Apple%20Clang-blue?logo=apple&logoColor=white) ![MSVC best effort](https://img.shields.io/badge/MSVC-best%20effort-blue) |
| **Platforms** | ![Linux](https://img.shields.io/badge/Linux-blue?logo=linux&logoColor=white) ![macOS](https://img.shields.io/badge/macOS-blue?logo=apple&logoColor=white) ![Windows](https://img.shields.io/badge/Windows-blue) |
| **Build** | ![C++ 20](https://img.shields.io/badge/C%2B%2B-20-blue?logo=cplusplus&logoColor=white) ![CMake 3.22+](https://img.shields.io/badge/CMake-3.22%2B-blue?logo=cmake&logoColor=white) ![header-only](https://img.shields.io/badge/header--only-blue) |

CI tests every combination of the backends on Linux with the oldest and the newest supported compilers and libraries (GCC 11 and 15, Clang 14 and 21), on macOS with Apple Clang and on Windows with MSVC; mp-units only on Linux, with GCC 15 and Clang 21 ([backends](backends.md)).

## Examples

Three examples of increasing complexity, which CI compiles and runs: units, then coordinate systems, points and vectors, then a matrix with mixed units.

=== "1. Units"

    ```cpp
    --8<-- "examples/quantity.cpp"
    ```

=== "2. Coordinate systems, points and vectors"

    ```cpp
    --8<-- "examples/camera.cpp"
    ```

=== "3. Matrices with mixed units"

    ```cpp
    --8<-- "examples/cart_pole.cpp"
    ```

## Where to go next

* [Quickstart](quickstart.md): add *wuzp* to a CMake project and compile a first program.
* Concepts: [units and quantities](concepts/units.md), [points and vectors](concepts/points-and-vectors.md), [coordinate systems and metrics](concepts/coordinate-systems.md), [tensors and index variance](concepts/tensors.md), [transformations](concepts/transformations.md), and [spatial vectors](concepts/spatial-vectors.md).
* [Backends](backends.md): the units and linear algebra libraries *wuzp* works with, and how to choose one.
* [Data in and out](data-in-and-out.md): values from and to plain Eigen, raw arrays and ROS 2.
* [Cookbook](cookbook/rigid-body-kinematics.md): worked examples from rigid body kinematics and Lagrangian mechanics.
* [Conventions](conventions.md): the transformation rules, the index placement and the notation, with their sources.
* [Comparison with mp-units and Boost.Units](comparison.md), [class hierarchy](class-hierarchy.md), [limitations](limitations.md), and the [API reference](api/index.html).

The [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md) record why *wuzp* works the way it does, with the sources of its conventions and the results of a review of its mathematical and physical soundness.
