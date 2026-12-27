# Units and quantities

A *quantity* is a value with a unit, e.g. `wuzp_eigen::QuantityD<wuzp_units::Force>`, and *quantities* (`wuzp::Quantities`) are a matrix of values with a unit per element.
Sums, differences and comparisons require equal units, products and quotients compute the unit of the result:

```cpp
using wuzp_eigen::QuantityD;
const QuantityD<wuzp_units::Mass> mass{2.0};
const QuantityD<wuzp_units::Acceleration> acceleration{3.0};
const QuantityD<wuzp_units::Force> force = mass * acceleration;  // kg m / s^2 = N
// mass + acceleration;  // Error: Units do not match.
```

The units are types, which the compiler removes: they cost nothing at run time, only at compile time.

## Units

The units backend defines the units, e.g. `wuzp_units::Length`, `wuzp_boost::Length` or `wuzp_mp_units::Length`, with the same names in every backend: `Dimensionless`, `Angle`, `Length`, `Area`, `Volume`, `Time`, `Mass`, `Velocity`, `Acceleration`, `AngularVelocity`, `AngularAcceleration`, `Frequency`, `Force`, `Torque` and `Energy` (see [Backends](../backends.md)).
Other units are computed with the traits of the core:

```cpp
using MassLength = wuzp::Product<wuzp_units::Mass, wuzp_units::Length>::type;  // kg m
using LengthPerAngle = wuzp::Division<wuzp_units::Length, wuzp_units::Angle>::type;
```

A quantity has the coherent SI unit of its dimension, e.g. `m` and not `km`: *wuzp* checks units, but never converts them inside, and values in other units are converted where they enter and leave (see [Non-coherent units at the boundary](#non-coherent-units-at-the-boundary)).
With mp-units, `wuzp_mp_units::UnitType<mp_units::si::newton>` accepts named units, but only coherent SI units.

**Angles are dimensionless**, with every units backend, like the SI treats them ([SI Brochure](https://www.bipm.org/en/publications/si-brochure), 9th edition, section 2.3.3): the angular velocity is `1/s` and the torque `N m`, so `v + ω × r` compiles without dividing by a radian, and code written for one units backend compiles with the others.
The price is that *wuzp* cannot tell `rad/s` from `Hz`, nor a torque from an energy (see [Limitations](../limitations.md) and the [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md#angles-are-dimensionless)).

## Heterogeneous units

Each element of quantities has its own unit, so a matrix can mix units, as long as the operations on it are consistent.
E.g. the mass matrix of a body with the coordinates `(x, y, φ)` has `kg` for the translations, `kg m^2` for the rotation and `kg m` for their coupling:

```cpp
using Mass = wuzp_units::Mass;
using MassLength = wuzp::Product<Mass, wuzp_units::Length>::type;
using MassLength2 = wuzp::Product<MassLength, wuzp_units::Length>::type;
using MassMatrixUnits = wuzp::TypeMatrix<3, 3, Mass, Mass, MassLength, Mass, Mass, MassLength, MassLength, MassLength, MassLength2>;
using MassMatrixQuantities = wuzp::Quantities<wuzp_eigen::ValueMatrix<double, 3, 3>, MassMatrixUnits>;
```

`TypeMatrix<Rows, Cols, Unit>` with a single unit gives all elements the same unit.
A matrix product requires all summands of an element to have the same unit, which holds for the matrices of linear maps, whose units have the form `M_ij = a_i / b_j` (Hart, [Multidimensional Analysis](https://doi.org/10.1007/978-1-4612-4208-6), 1995).
The inverse of such a matrix has the units `b_i / a_j`, and `inverse()` and `determinant()` reject matrices whose units do not have this form.

## Non-coherent units at the boundary

Encoders, IMUs and CAD files deliver values in degrees, degrees per second or millimetres.
`wuzp::fromUnit()` converts them into quantities or tensors, of any size and value matrix backend, and `wuzp::toUnit()` converts them back, with a *scale* of `<wuzp/core/Scale.hpp>`, which names a coherent unit and the factor to it, e.g. `π/180` and `Angle` for the degree:

```cpp
using AngularVelocity = wuzp::AngularVelocityVector3<wuzp_eigen::ValueMatrix, double, ImuFrame>;
using Angle = wuzp_eigen::QuantityD<wuzp_units::Angle>;

const wuzp_eigen::ValueVectorD<3> gyroscope{90.0, 0.0, -45.0};  // deg/s
const AngularVelocity angularVelocity = wuzp::fromUnit<AngularVelocity>(gyroscope, wuzp::scales::degreePerSecond);  // rad/s
const Angle joint = wuzp::fromUnit<Angle>(30.0, wuzp::scales::degree);                                               // rad
const double jointInDegrees = wuzp::toUnit(joint, wuzp::scales::degree);                                             // ≈ 30

using Length = wuzp_eigen::QuantityD<wuzp_units::Length>;
constexpr wuzp::Scale<wuzp::scales::LengthOf, std::micro> micrometre{};  // a scale of your own, with an SI prefix
const Length thickness = wuzp::fromUnit<Length>(250.0, micrometre);   // 0.00025 m
// wuzp::fromUnit<Length>(30.0, wuzp::scales::degree);  // Error: Units do not match: ...
```

* The scales in `wuzp::scales` are `degree`, `turn`, `degreePerSecond`, `revolutionPerMinute`, `millimetre`, `centimetre`, `kilometre`, `gram`, `minute`, `hour` and `kilometrePerHour`, and work with every units backend.
  Others are declared like them, with a unit selector of `wuzp::scales`, which selects a unit by its name, e.g. `LengthOf` or `VolumeOf`, and a `std::ratio`, e.g. an SI prefix, like `micrometre` above (see `wuzp::Scale`).
* Every element must have the coherent unit of the scale, which is checked at compile time: a vector with different units, e.g. a pose in millimetres and degrees, is built from its converted quantities.
* The values must be floating-point values, since the factors are not integers in general.
  A factor is a numerator, a `std::ratio`'s numerator, times `π` for the angles, and a denominator, the `std::ratio`'s denominator: `fromUnit()` computes `value * numerator / denominator`, and `toUnit()` computes `value * denominator / numerator`.
  So a conversion whose numerator or denominator is one, and the other one exact in the value type, is correctly rounded, e.g. `1500 mm` is exactly `1.5 m`: this holds for the SI prefixes up to `10^22` with `double` and `10^10` with `float`, but not for the factors with `π`, which is rounded itself.
* A scale only multiplies: units with an offset, e.g. the degree Celsius, are not scales.

**Revolutions per minute are an angular velocity, not a frequency.**
Angles are dimensionless in *wuzp* (see [Units](#units)), so `Hz` and `rad/s` are the same unit, `1/s`, and the types cannot catch the factor of `2π` between a frequency and an angular velocity, which the SI Brochure warns about (section 2.3.4).
`revolutionPerMinute` converts into an angular velocity, `2π/60 rad/s` per revolution per minute: `wuzp::fromUnit<QuantityD<Frequency>>(60.0, wuzp::scales::revolutionPerMinute)` compiles, but is `2π ≈ 6.28`, not `1 Hz`.
Likewise, `fromQuantity()` (see below) converts a quantity of mp-units or Boost.Units in `Hz` into an angular velocity of the same value in `rad/s`, e.g. `60 Hz` into `60 rad/s`, not `2π · 60 rad/s`.

**mp-units and Boost.Units** convert their own quantities, in any of their units, so that code that uses them keeps its units at the boundary: `<wuzp_mp_units/conversions.hpp>` and `<wuzp_boost/conversions.hpp>` define `fromQuantity()` and `toQuantity()` for single quantities, which convert with mp-units' `numerical_value_in()` and Boost.Units' conversions, in the common type of the values of both, e.g. in `double` for a quantity of `float` values and a target of `double` values, and reject a quantity whose values would narrow into the target's, e.g. `double` values into `float` values, like the constructors do:

```cpp
namespace si = mp_units::si;
using Angle = wuzp_eigen::QuantityD<wuzp_mp_units::Angle>;

const Angle joint = wuzp_mp_units::fromQuantity<Angle>(30.0 * si::degree);                               // rad
const mp_units::quantity<si::degree, double> jointInDegrees = wuzp_mp_units::toQuantity(joint, si::degree);  // ≈ 30°
```

* `fromQuantity()` builds quantities or a tensor of a single element: a vector is built with `fromUnit()`, or from its converted quantities.
* The quantities of mp-units and Boost.Units are differences, so a quantity in a unit with an offset converts as a difference, e.g. a temperature difference of `20 °C` into one of `20 K`.
  An absolute value in such a unit, e.g. a temperature of `20 °C`, is a quantity point of mp-units or a quantity of an `absolute<>` unit of Boost.Units, which `fromQuantity()` does not take: convert it into the quantity from the origin that the target means first, e.g. with mp-units' `point.quantity_from(mp_units::si::absolute_zero)` for a temperature from absolute zero.
* Boost.Units converts degrees with `2π` rounded to `6.28318530718`, so its angles in degrees are accurate to about `1e-13`, relatively; `wuzp::scales::degree` uses `π` in the precision of the value type.

### Why only coherent units inside

Every element of quantities has its unit as a type, and with coherent units, "equations between the numerical values of quantities take exactly the same form as the equations between the quantities themselves" ([SI Brochure](https://www.bipm.org/en/publications/si-brochure), 9th edition, section 2.3.4).
So the values of a sum or of a matrix product are the sum or the matrix product of the values, without factors: the checks of the units cost nothing at run time, and the linear algebra is that of Eigen or Blitz++, without hidden multiplications or rounding.
If an element could be in `mm` and another in `m`, every sum and every matrix product would have to scale its summands at run time, by a factor per summand that the kernels of the linear algebra libraries cannot apply.
mp-units and Boost.Units would need these factors too: they convert between the scales of a unit with a multiplication at run time.
So *wuzp* converts where values enter and leave, once per value and visibly in the code, rather than inside every operation (see the [design notes](https://github.com/remod/wuzp/blob/master/DESIGN.md#coherent-units-inside-conversions-at-the-boundary)).

## Units in compiler errors

Most checks fail with a message, e.g. "Units do not match.", but some errors only show the types, above all those of a copy initialization, e.g. `const QuantityD<Force> force = mass * velocity;` (see [Limitations](../limitations.md)).
Compilers print the units in them as the types of the units backend.
With *wuzp*'s own units, these are the powers of the base units, without the ones with a zero exponent, so GCC reports for the example above, shortened by the namespaces:

```text
error: conversion from 'Quantities<[...],TypeMatrixImpl<[...],tuple<Unit<SiUnit<kg<1>, m<1>, s<-1> > >>>>' to
non-scalar type 'Quantities<[...],TypeMatrixImpl<[...],tuple<Unit<SiUnit<kg<1>, m<1>, s<-2> > >>>>' requested
```

The expression is in `kg m/s`, and the force in `kg m/s^2`.
Vectors and matrices list the unit of every element, row by row.

| Type in the error | Unit |
| --- | --- |
| `SiUnit<kg<1>, m<1>, s<-2>>` | `kg m/s^2`, i.e. `N` |
| `SiUnit<m<1, 2>>` | `m^(1/2)` |
| `SiUnit<>` | `1`, i.e. dimensionless, also an angle |
| `[2 * ...]` or `[...]` | Arguments that are the same in both types, which Clang (`[2 * ...]`) and GCC (`[...]`) leave out |

mp-units prints its units similarly, e.g. `derived_unit<kilo_<gram>, metre, per<power<second, 2>>>`.
Boost.Units prints a list of the dimensions, e.g. `dim<time_base_dimension, static_rational<-2, 1>>` for `1/s^2`, followed by its system of units, which is the same for every unit.
If an error is hard to read, use braces, e.g. `const QuantityD<Force> force{mass * velocity};`: then the first error is "Units do not match.".

## Functions of quantities

The functions compute the unit of the result, and reject invalid units at compile time, e.g. `sin()` of a length or `atan2()` of a length and a time:

```cpp
using wuzp_eigen::QuantityD;
const QuantityD<wuzp_units::Length> side = wuzp::sqrt(QuantityD<wuzp_units::Area>{2.0});
const QuantityD<wuzp_units::Angle> angle = wuzp::atan2(QuantityD<wuzp_units::Length>{1.0}, side);
// wuzp::sin(side);  // Error: sin, cos, tan, asin, acos, atan, exp and log need dimensionless quantities, e.g. angles or ratios of lengths.
```

* `pow<P>(q)` and `pow<P, Q>(q)` raise a quantity to a rational power, e.g. `pow<2>(length)` is an area and `pow<1, 2>(area)` a length.
  A negative value has a real power if the reduced denominator `Q` is odd, e.g. `pow<1, 3>()` of `-8 m^3` is `-2 m`; otherwise the power of a floating point value is NaN, like with `std::pow`, and that of an integer value throws `std::domain_error`.
  `sqrt()` and `cbrt()` are `pow<1, 2>()` and `pow<1, 3>()`, computed with `std::sqrt` and `std::cbrt`.
* `abs()` keeps the unit.
* `sin()`, `cos()` and `tan()` take a dimensionless quantity with floating-point values, e.g. an angle in radians, and return a dimensionless quantity; `asin()`, `acos()` and `atan()` take a dimensionless quantity with floating-point values and return an angle, which is dimensionless too.
  `exp()` and `log()`, the natural logarithm, take and return dimensionless quantities with floating-point values.
* `atan2(y, x)` takes two quantities with the same unit, e.g. lengths, and returns the angle of the point `(x, y)` in `[-π, π]`, like [`std::atan2`](https://en.cppreference.com/w/cpp/numeric/math/atan2).
  `hypot(x, y)`, `min()` and `max()` take two quantities with the same unit and return a quantity of that unit.
* The functions of one argument apply elementwise to quantities of any size, also with heterogeneous units, like the functions of Eigen's arrays: e.g. `pow<2>()` of a vector of a length and a time is a vector of an area and a squared time, and `exp()` of a matrix is not its matrix exponential.
  `atan2()`, `hypot()`, `min()` and `max()` take single quantities.
* `isApprox(other, precision)` compares relatively, like Eigen's `isApprox` (see [Limitations](../limitations.md)).

## Value types

Quantities, tensors and transformations take the value type as a parameter, e.g. `double`, `float` or `int`.
An element of another arithmetic type is accepted if the common type of both is the value type: a vector of `double` can be constructed from `int`s, and `2 * v` is valid, while a vector of `int` rejects `1.5` and `2.5 * v`, which would truncate them.
Operations whose result is not an integer, e.g. the norm, `pow<1, 2>()` or `hypot()`, are computed in floating point and truncated for integer values, like Eigen does; the powers and `hypot()` are truncated exactly, e.g. `pow<2, 3>()` of `8 m^3` is `4 m^2`, and throw `std::range_error` if the result does not fit into the value type.
The matrix inverse, the trigonometric functions, `exp()` and `log()` of integer values are rejected.
