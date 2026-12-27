# Changelog

All notable changes to *wuzp* are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and *wuzp* follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html) (see [CONTRIBUTING.md](CONTRIBUTING.md#versioning)).

## [Unreleased]

## [1.1.0] - 2026-12-27

### Changed

- Compiler errors name the base units of *wuzp*'s own units, e.g. `SiUnit<kg<1>, m<1>, s<-2>>` for a force, instead of seven `ReducedRational` exponents (see [Units in compiler errors](https://remod.github.io/wuzp/concepts/units/#units-in-compiler-errors)).
  For this, `wuzp_units::UnitImpl` is now an alias of an internal type.
  Code that names units with it or with `CreateIntegerUnitImpl` still compiles, but, as an exception to the versioning policy shortly after 1.0.0, code that specializes a template for `UnitImpl<...>`, deduces its exponents or forward-declares it does not.

### Fixed

- A `blitz::Array` of the wrong size is rejected with `std::invalid_argument` when values, quantities, tensors or transformations are built from it or it is passed to `setImplementation()`, instead of being read and written out of its bounds.
  A value matrix backend whose matrices know their size only at run time specializes the new, optional trait `HasMatrixSize` for this.
- Values built from an expression of `blitz::Array`s whose indices do not start at zero are no longer read out of bounds, and `setImplementation()` also works on moved-from values and with matrices that cannot be assigned.

## [1.0.0] - 2026-12-26

The first release.

### Added

- Compile-time checks for units, coordinate systems, points vs. vectors and the variance of indices (vectors, covectors and tensors of rank 0 to 2) on the value matrices of [Eigen](https://eigen.tuxfamily.org/) and [Blitz++](https://github.com/blitzpp/blitz), with a unit for every element of a matrix, e.g. of a mass matrix. With Eigen, *wuzp* is as fast as plain Eigen.
- Units from *wuzp*'s own coherent SI units, [Boost.Units](https://www.boost.org/doc/libs/release/libs/units/) or [mp-units](https://mpusz.github.io/mp-units/).
- Conversions at the boundary: `wuzp::fromUnit()` and `wuzp::toUnit()` convert values in non-coherent units, e.g. degrees, millimetres or revolutions per minute, with the scales of `wuzp::scales` or your own, and the mp-units and Boost.Units backends convert their own quantities; inside, *wuzp* only uses coherent SI units.
- Header-only, for C++20: GCC 11 or newer, Clang 14 or newer, Apple Clang and MSVC (best effort), with Eigen 3.4 and 5, Blitz++ 1.0.2 or newer, Boost.Units 1.74 or newer and mp-units 2.5 or newer (tested on Linux with GCC 15 and Clang 21), see [Backends](https://remod.github.io/wuzp/backends/).
- Coordinate systems with a metric, Euclidean or Minkowski, and batches of vectors and points.
- Active and passive rotations, translations, proper rigid transformations and linear transformations, passive Lorentz transformations, and Jacobians, which push forward vectors and pull back covectors. Passive transformations compose in the order of [Drake's monogram notation](https://drake.mit.edu/doxygen_cxx/group__multibody__notation.html).
- Three-dimensional rotations of floating point values convert from and to unit quaternions, angle-axis, rotation vectors and Euler angles ZYX and XYZ, and have manifold operations and time derivatives like those of [kindr](https://github.com/ANYbotics/kindr).
- Rotations and Lorentz transformations check that they are valid in debug builds, i.e. if `NDEBUG` is not defined, and throw `std::invalid_argument` otherwise; `makeUnchecked()` skips the check.
- Spatial velocities, accelerations and forces (twists and wrenches), which know the point they are about, and velocities and accelerations also the frame a motion is measured in, like [Drake's spatial vectors](https://drake.mit.edu/doxygen_cxx/group__multibody__spatial__vectors.html): all of them shift to other points, velocities and accelerations compose, and velocities and forces map by the adjoint of a rigid transformation, with the transport formulas of rigid body kinematics.
- Values in and out: `getImplementation()` returns the value matrix backend's matrix of every type that wraps one, e.g. an `Eigen::Array`, their explicit constructors take one, and `fromXyz()`, `toXyz()`, `fromXyzw()` and `toXyzw()` convert from and to types with `x`, `y`, `z` (and `w`) members, such as the messages of ROS 2, without depending on ROS 2.
- A CMake package with a component per backend, for `find_package()` and FetchContent, and a [documentation site](https://remod.github.io/wuzp/) with an API reference.

[Unreleased]: https://github.com/remod/wuzp/compare/v1.1.0...master
[1.1.0]: https://github.com/remod/wuzp/releases/tag/v1.1.0
[1.0.0]: https://github.com/remod/wuzp/releases/tag/v1.0.0
