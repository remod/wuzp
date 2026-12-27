# Backends

*wuzp* does not do arithmetic itself: a *value matrix backend* stores and computes the values, and a *units backend* defines the units.
The core only adds the checks, through traits that each backend specializes for its library.

| Kind | Backend | Header | Namespace | Library |
| --- | --- | --- | --- | --- |
| Units | *wuzp*'s own units | `<wuzp_units/Unit.hpp>` | `wuzp_units` | none: products of powers of the seven SI base units, with reduced rationals as exponents |
| Units | Boost.Units | `<wuzp_boost/Unit.hpp>` | `wuzp_boost` | [Boost.Units](https://www.boost.org/doc/libs/release/libs/units/), 1.74 or newer |
| Units | mp-units | `<wuzp_mp_units/Unit.hpp>` | `wuzp_mp_units` | [mp-units](https://mpusz.github.io/mp-units/), 2.5 or newer |
| Values | Eigen | `<wuzp_eigen/ValueMatrix.hpp>` | `wuzp_eigen` | [Eigen](https://eigen.tuxfamily.org/), 3.4 or 5 |
| Values | Blitz++ | `<wuzp_blitz/ValueMatrix.hpp>` | `wuzp_blitz` | [Blitz++](https://github.com/blitzpp/blitz), 1.0.2 or newer |

Every feature works with every combination of a units and a value matrix backend: the tests run against all of them, which also proves that the core does not depend on one implementation.

## Choosing a backend

**Units.**
*wuzp*'s own units need no dependency and are the default.
Use Boost.Units or mp-units if your code already uses them: the units of *wuzp* then wrap the units of that library, e.g. `wuzp_boost::Length` is `wuzp::Unit<boost::units::si::length>`, and `<wuzp_boost/conversions.hpp>` and `<wuzp_mp_units/conversions.hpp>` convert the quantities of that library, in any of its units, e.g. degrees, from and into those of *wuzp* (see [Non-coherent units at the boundary](concepts/units.md#non-coherent-units-at-the-boundary)).
Like the constructors, `fromQuantity()` rejects a quantity whose value would narrow into the value type of the target, e.g. a quantity of `double` values into a target of `float` values.
These quantities are differences, also in a unit with an offset, e.g. a temperature difference in `°C`: absolute values in such units, mp-units' quantity points and Boost.Units' `absolute<>` quantities, are not converted, but converted by your code into the quantities from the origin that *wuzp* means, e.g. absolute zero.
For the same reason, `toQuantity()` takes a `wuzp::Quantity`, not a tensor: converting a point into a difference would lose that it is a point, so its components are converted explicitly, e.g. `toQuantity(timePoint.getQuantity(), si::minute)`, while `fromQuantity()` builds any tensor of a single element, also a point, whose type states what the difference means, e.g. a time point that far from its epoch.
mp-units needs newer compilers (GCC 12 or Clang 16, but not 19), and is tested on Linux only.

A program uses exactly one units backend: using two of them, also in different translation units, violates the [one definition rule](https://en.cppreference.com/w/cpp/language/definition#One_Definition_Rule).

**Values.**
Eigen is the choice for performance: with it, *wuzp* is as fast as plain Eigen (see the [benchmarks](https://github.com/remod/wuzp/blob/master/benchmarks/README.md)).
With Blitz++, every evaluated result allocates an array, so it is slower ([#58](https://github.com/remod/wuzp/issues/58)); it computes matrix inverses and determinants by Gauss-Jordan elimination with partial pivoting, without LAPACK.

A program can use several value matrix backends, also in one translation unit, but values of different backends cannot be combined.
The value matrix backend defines the quantities with a value type, e.g. `wuzp_eigen::QuantityD<Unit>`, and the tensor aliases and transformations take its `ValueMatrix` as a parameter:

```cpp
#include <wuzp/wuzp.hpp>
#include <wuzp_blitz/ValueMatrix.hpp>
#include <wuzp_boost/Unit.hpp>

using Force = wuzp_blitz::QuantityD<wuzp_boost::Force>;
using Position = wuzp::PositionVector3<wuzp_blitz::ValueMatrix, double, WorldFrame>;
```

## Platforms

*wuzp* is tested on Linux with GCC 11 to 15 and Clang 14 to 21, on macOS with Apple Clang, and on Windows with MSVC (on a best-effort basis), with every backend combination except mp-units, which is only tested on Linux with GCC 15 and Clang 21.

## Writing a backend

To adapt another library, specialize the traits of the core like the existing backends do.
The concepts in [`wuzp/core/concepts.hpp`](https://github.com/remod/wuzp/blob/master/wuzp/include/wuzp/core/concepts.hpp) list what the core needs: `ValueMatrixBackend`, `InvertibleValueMatrixBackend` and `UnitSystem`.
[Writing a backend](https://github.com/remod/wuzp/blob/master/CONTRIBUTING.md#writing-a-backend) explains what a backend provides and how to check it, with minimal example backends, the archetypes, which provide exactly what the concepts require.

Check the concepts in the tests of the backend, rather than in its headers, where the check would cost compile time in every translation unit of its users:

```cpp
static_assert(wuzp::ValueMatrixBackend<my_backend::ValueMatrix>);
static_assert(wuzp::UnitSystem<wuzp::AccessUnits<wuzp::AccessImplementation<double>>>);
```
