# Limitations

**Rank.**
Tensors have rank 0, 1 or 2: e.g. the outer product of two vectors is supported, but not that of a vector and a matrix.

**Angles are dimensionless**, with every units backend, like the SI treats them, so *wuzp* cannot tell `rad/s` from `Hz`, nor a torque from an energy, `sin()`, `cos()` and `tan()` take any dimensionless quantity with floating-point values, and `asin()`, `acos()`, `atan()` and `atan2()` return dimensionless quantities (see the [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md#angles-are-dimensionless)).

**Coordinate systems** are axes, an origin and a constant metric, Euclidean, i.e. orthonormal axes, or Minkowski.
Other metrics, e.g. of axes that are not orthonormal or of curvilinear coordinates, whose metric depends on the position, are not modeled (see [Coordinate systems and metrics](concepts/coordinate-systems.md)).

**Moving frames** are only tracked by the spatial vectors: a passive transformation of a tensor, e.g. of a velocity, re-expresses it, without adding the velocity of the frame or `ω × r`, and a torque tensor is not shifted to another point.
`SpatialVelocity`, `SpatialAcceleration` and `SpatialForce` record the frames and the point, and their shifts and compositions apply the transport formulas; `velocityOfBodyFixedPoint()` and `accelerationOfBodyFixedPoint()` apply them to vectors (see [Spatial vectors](concepts/spatial-vectors.md) and the [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md#spatial-vectors)).
Spatial inertias and momenta, spatial Jacobians, the parts of a spatial vector as one 6-vector, the spatial accelerations of Featherstone and planar spatial vectors are not modeled, and active transformations do not transform spatial vectors: passive rotations and rigid transformations re-express them about the same point, and `adjoint()` also moves the point of spatial velocities and forces.

**Cross products** return vectors, which is right under proper rotations in right-handed orthonormal bases, but not under reflections or other linear transformations, which must transform the factors instead (see [Tensors and index variance](concepts/tensors.md#cross-product)).

**Approximate comparison.**
`isApprox()` compares relatively, like Eigen's, so it cannot compare with zero, and for points it depends on the origin: compare the distance of points with an absolute tolerance instead, e.g. `(p - q).norm().getValue() <= 1e-9`.

**Powers of negative quantities.**
`pow<1, 3>()` of a negative quantity is its real cube root, like `std::cbrt`, but `pow<1, 2>()` of a negative quantity has no real result: it is NaN for floating point values, like `std::pow`, and throws `std::domain_error` for integer values.

**Functions of matrices.**
The functions of one argument, e.g. `sqrt()`, `abs()` and `exp()`, apply elementwise: there are no matrix functions, e.g. no matrix exponential.
`atan2()`, `hypot()`, `min()` and `max()` only take single quantities (see [Functions of quantities](concepts/units.md#functions-of-quantities)).

**Rotations.**
Quaternions are only conversions of the rotations, without a quaternion algebra of their own.
At the gimbal lock of Euler angles, their derivatives are not defined, and the results are not finite or arbitrarily large.
`pseudoInverse()` only takes matrices of full rank, and rejects units for which the pseudo-inverse would depend on the choice of units: use a weighted pseudo-inverse for them.

**Unit conversions.**
*wuzp* only uses coherent SI units inside, e.g. `m` and `rad`, not `km` or degrees, so that sums and matrix products need no factors: values in other units are converted where they enter and leave, with `wuzp::fromUnit()` and `wuzp::toUnit()` and a scale, e.g. `wuzp::scales::degree`, or with the conversions of mp-units and Boost.Units (see [Non-coherent units at the boundary](concepts/units.md#non-coherent-units-at-the-boundary)).
A scale converts values that all have its unit, with floating-point values, and only multiplies, so units with an offset, e.g. the degree Celsius, are not supported.
`fromQuantity()` of mp-units and Boost.Units converts quantities, i.e. differences, so a quantity in `°C` converts as a temperature difference: absolute values in units with an offset, mp-units' quantity points and Boost.Units' `absolute<>` quantities, are converted by your code.
Since angles are dimensionless, `Hz` and `rad/s` are the same unit, so the conversions cannot catch a missing factor of `2π`, e.g. `wuzp::scales::revolutionPerMinute` converts into an angular velocity in `rad/s`, also into a quantity meant as a frequency.
With mp-units, `wuzp_mp_units::UnitType` accepts named units such as `si::newton`, but only coherent SI units, e.g. not kilometres, grams or degrees.

**Errors of copy initialization.**
A conversion that fails a check, e.g. of a mass times a velocity into a force, is explicit, so that type traits report it as invalid and overloads for different coordinate systems are not ambiguous.
Direct initialization, e.g. `const ForceVector3<...> force{mass * velocity};`, gives the message of the check, e.g. "Units do not match.", as the first error with every compiler.
Copy initialization, `const ForceVector3<...> force = mass * velocity;`, fails with the compiler's conversion error instead, e.g. "conversion from ... to non-scalar type ... requested": with Clang, its notes name the failed check, e.g. "because 'UnitsMatch<...>' evaluated to false", with GCC it has no notes, but the error itself names the units (see [Units in compiler errors](concepts/units.md#units-in-compiler-errors) and the [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md#invalid-conversions-are-explicit)).

**Matrices whose size is only known at run time.**
The constructors take the matrices of the value matrix backend and everything that they are constructible from (see [Data in and out](data-in-and-out.md)), but do not check a size that is only known at run time: that of a `blitz::Array` is not checked at all ([#94](https://github.com/remod/wuzp/issues/94)), and that of a dynamic Eigen matrix or map, e.g. an `Eigen::VectorXd` or an `Eigen::Map<const Eigen::VectorXd>`, only by Eigen's assertions in debug builds.

**Expressions of the value matrix libraries.**
The results of *wuzp*'s operations are evaluated, so they can be stored in `auto` variables, also when they are computed from temporaries.
Only the expressions of the value matrix libraries themselves, e.g. Eigen expressions built from `getImplementation()`, can refer to temporaries (see [Eigen's pitfalls](https://eigen.tuxfamily.org/dox/TopicPitfalls.html)).

**Blitz++** is slower than Eigen, since every evaluated result allocates an array ([#58](https://github.com/remod/wuzp/issues/58)).
It cannot be installed with the Debian package `libblitz0-dev` when compiled with Clang, because the package does not contain a required header file: build and install it from [GitHub](https://github.com/blitzpp/blitz) instead ([blitzpp/blitz#177](https://github.com/blitzpp/blitz/issues/177)).

**Compile time.**
With Eigen, the same computations take about 20-45% longer to compile than with plain Eigen (see the [benchmarks](https://github.com/remod/wuzp/blob/master/benchmarks/README.md#compile-time)).
