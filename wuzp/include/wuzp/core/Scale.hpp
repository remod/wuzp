#pragma once

#include <cstdint>
#include <numbers>
#include <ratio>
#include <type_traits>

#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/ValuesWrapper.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"

// Conversions from and into units that are not coherent, e.g. degrees or millimetres, where values enter and leave wuzp.
//
// wuzp only uses coherent SI units inside, for which "equations between the numerical values of quantities take exactly the same
// form as the equations between the quantities themselves" (SI Brochure, 9th edition, section 2.3.4,
// https://www.bipm.org/en/publications/si-brochure). Every element of a matrix has its unit as a type, and with coherent units,
// the sums and the matrix products of the values need no factors: the checks cost nothing at run time, and the linear algebra
// has no hidden multiplications or rounding. Values in other units, e.g. of encoders, IMUs or CAD files, are converted once,
// where they enter and leave, with fromUnit() and toUnit() and a Scale, e.g. scales::degree, and the quantities of mp-units and
// Boost.Units with the conversions of these libraries, in wuzp_mp_units/conversions.hpp and wuzp_boost/conversions.hpp (see
// "Coherent units inside, conversions at the boundary" in DESIGN.md).

namespace wuzp {

//! \addtogroup unit_conversions
//! @{

namespace internal {

template <typename T>
struct IsRatio : std::false_type {};
template <std::intmax_t NumeratorV_, std::intmax_t DenominatorV_>
struct IsRatio<std::ratio<NumeratorV_, DenominatorV_>> : std::true_type {};

}  // namespace internal

//! A std::ratio, e.g. std::milli or std::ratio<1, 180>.
template <typename T>
concept AnyRatio = internal::IsRatio<T>::value;

/**
 * The scale of a unit that is not coherent, e.g. the degree or the millimetre: its coherent SI unit and the factor to it, e.g.
 * the angle and pi / 180 for the degree, 1 deg = (pi / 180) rad, so that a value v in the scale is v * factor in the coherent unit
 * (SI Brochure, 9th edition, https://www.bipm.org/en/publications/si-brochure: section 2.3.4 for the coherent units, chapter 3
 * for the prefixes and chapter 4 for other units, e.g. the degree and the minute). The SI prefixes are the std::ratio's of the
 * same names, e.g. std::milli for the millimetre, and those of the unit of mass attach to the gram, e.g. the milligram is
 * std::micro of the kilogram. A scale only multiplies: units with an offset, e.g. the degree Celsius, are not scales. The scales
 * of wuzp are in the namespace scales, e.g. scales::degree, and others are declared like them, with the unit selectors of
 * the namespace scales, e.g. the micrometre as `Scale<scales::LengthOf, std::micro>` or the litre as
 * `Scale<scales::VolumeOf, std::milli>`. fromUnit() and toUnit() convert values in a scale.
 * @tparam UnitOfT_ The coherent unit, an alias template that selects it from the units of a units backend (see UnitSystem), e.g.
 * scales::LengthOf, so that a scale is the same with every units backend.
 * @tparam RatioT_ The rational part of the factor, e.g. std::milli for the millimetre or std::ratio<1, 180> for the degree.
 * @tparam TimesPiV_ Whether the factor is RatioT_ times pi, e.g. pi / 180 for the degree.
 */
template <template <typename> typename UnitOfT_, AnyRatio RatioT_, bool TimesPiV_ = false>
struct Scale {
  //! The coherent unit in the units UnitsT_ of a units backend, e.g. AccessUnits<AccessImplementation<double>>.
  template <typename UnitsT_>
  using UnitT = UnitOfT_<UnitsT_>;

  //! The numerator of the factor in the value type ValueT_, RatioT_::num, times pi if TimesPiV_, computed in long double, so that
  //! it has the precision of every floating point type.
  template <typename ValueT_>
  static constexpr ValueT_ numerator =
      static_cast<ValueT_>(static_cast<long double>(RatioT_::num) * (TimesPiV_ ? std::numbers::pi_v<long double> : 1.0L));
  //! The denominator of the factor in the value type ValueT_, RatioT_::den. fromUnit() multiplies a value by the numerator and
  //! then divides it by the denominator, and toUnit() multiplies it by the denominator and then divides it by the numerator. So a
  //! conversion whose numerator or denominator is one, and the other one exact in the value type, rounds once and is correctly
  //! rounded, e.g. 1500 mm is exactly 1.5 m: this holds for the SI prefixes up to 10^22 for double and 10^10 for float, whose
  //! powers of 10 are exact, but not for the factors with pi, which is rounded itself.
  template <typename ValueT_>
  static constexpr ValueT_ denominator = static_cast<ValueT_>(RatioT_::den);
};

//! @}

//! The scales of wuzp, the units that are not coherent which robotics uses most: the degree, the minute and the hour of the SI
//! Brochure (chapter 4, Table 8), the millimetre, the centimetre, the kilometre and the gram, and the turn, the revolution per
//! minute and the kilometre per hour, and the unit selectors, with which other scales are declared, e.g. the micrometre as
//! `Scale<scales::LengthOf, std::micro>`. They are in a namespace of their own, so that `using namespace wuzp;` does not bring
//! their common names, e.g. hour or degree, into scope, where local variables of the same names would hide them, which Clang's
//! -Wshadow reports.
//! \ingroup unit_conversions
namespace scales {

//! \addtogroup unit_conversions
//! @{

// The unit selectors: the coherent units of the units of a units backend, UnitsT_, e.g. AccessUnits<AccessImplementation<double>>,
// by their names in UnitSystem, for the parameter UnitOfT_ of Scale, so that a scale is the same with every units backend.
//! The unit selector of dimensionless quantities, UnitsT_::Dimensionless.
template <typename UnitsT_>
using DimensionlessOf = typename UnitsT_::Dimensionless;
//! The unit selector of angles, UnitsT_::Angle, e.g. of scales::degree.
template <typename UnitsT_>
using AngleOf = typename UnitsT_::Angle;
//! The unit selector of lengths, UnitsT_::Length, e.g. of scales::millimetre.
template <typename UnitsT_>
using LengthOf = typename UnitsT_::Length;
//! The unit selector of masses, UnitsT_::Mass, e.g. of scales::gram.
template <typename UnitsT_>
using MassOf = typename UnitsT_::Mass;
//! The unit selector of times, UnitsT_::Time, e.g. of scales::minute.
template <typename UnitsT_>
using TimeOf = typename UnitsT_::Time;
//! The unit selector of areas, UnitsT_::Area.
template <typename UnitsT_>
using AreaOf = typename UnitsT_::Area;
//! The unit selector of volumes, UnitsT_::Volume.
template <typename UnitsT_>
using VolumeOf = typename UnitsT_::Volume;
//! The unit selector of velocities, UnitsT_::Velocity, e.g. of scales::kilometrePerHour.
template <typename UnitsT_>
using VelocityOf = typename UnitsT_::Velocity;
//! The unit selector of accelerations, UnitsT_::Acceleration.
template <typename UnitsT_>
using AccelerationOf = typename UnitsT_::Acceleration;
//! The unit selector of frequencies, UnitsT_::Frequency.
template <typename UnitsT_>
using FrequencyOf = typename UnitsT_::Frequency;
//! The unit selector of angular velocities, UnitsT_::AngularVelocity, e.g. of scales::degreePerSecond.
template <typename UnitsT_>
using AngularVelocityOf = typename UnitsT_::AngularVelocity;
//! The unit selector of angular accelerations, UnitsT_::AngularAcceleration.
template <typename UnitsT_>
using AngularAccelerationOf = typename UnitsT_::AngularAcceleration;
//! The unit selector of forces, UnitsT_::Force.
template <typename UnitsT_>
using ForceOf = typename UnitsT_::Force;
//! The unit selector of energies, UnitsT_::Energy.
template <typename UnitsT_>
using EnergyOf = typename UnitsT_::Energy;
//! The unit selector of torques, UnitsT_::Torque.
template <typename UnitsT_>
using TorqueOf = typename UnitsT_::Torque;

//! The degree, 1 deg = (pi / 180) rad (SI Brochure, chapter 4, Table 8).
inline constexpr Scale<AngleOf, std::ratio<1, 180>, true> degree{};
//! The turn, a full revolution, 2 pi rad, four right angles: the SI Brochure defines a right angle as pi / 2 rad (section
//! 2.3.4, Table 4, note b), but does not list the turn.
inline constexpr Scale<AngleOf, std::ratio<2>, true> turn{};
//! The degree per second, (pi / 180) rad/s, e.g. of a gyroscope.
inline constexpr Scale<AngularVelocityOf, std::ratio<1, 180>, true> degreePerSecond{};
/**
 * The revolution per minute, 1 r/min = 2 pi rad / 60 s = (pi / 30) rad/s, e.g. of a motor: it converts into an angular velocity
 * in rad/s, not into a rotational frequency in Hz, which would be 1/60 Hz per r/min. Angles are dimensionless in wuzp (see
 * "Angles are dimensionless" in \design{angles-are-dimensionless}), so Hz and rad/s are the same unit, 1/s, and the types cannot catch the
 * factor of 2 pi between them that the SI Brochure warns about (section 2.3.4): e.g.
 * fromUnit<QuantityD<Frequency>>(60.0, revolutionPerMinute) compiles and is 2 pi = 6.28, not 1 Hz. A rotational frequency in Hz is the
 * value in r/min divided by 60.
 */
inline constexpr Scale<AngularVelocityOf, std::ratio<1, 30>, true> revolutionPerMinute{};
//! The millimetre, 10^-3 m (SI Brochure, chapter 3, Table 7).
inline constexpr Scale<LengthOf, std::milli> millimetre{};
//! The centimetre, 10^-2 m (SI Brochure, chapter 3, Table 7).
inline constexpr Scale<LengthOf, std::centi> centimetre{};
//! The kilometre, 10^3 m (SI Brochure, chapter 3, Table 7).
inline constexpr Scale<LengthOf, std::kilo> kilometre{};
//! The gram, 10^-3 kg: the kilogram is the coherent unit of mass, and the prefixes attach to the gram (SI Brochure, chapter 3).
inline constexpr Scale<MassOf, std::milli> gram{};
//! The minute, 1 min = 60 s (SI Brochure, chapter 4, Table 8).
inline constexpr Scale<TimeOf, std::ratio<60>> minute{};
//! The hour, 1 h = 3600 s (SI Brochure, chapter 4, Table 8).
inline constexpr Scale<TimeOf, std::ratio<3600>> hour{};
//! The kilometre per hour, 1 km/h = (1000 / 3600) m/s.
inline constexpr Scale<VelocityOf, std::ratio<1000, 3600>> kilometrePerHour{};

//! @}

}  // namespace scales

//! \addtogroup unit_conversions
//! @{

namespace internal {

template <typename T>
struct IsScale : std::false_type {};
template <template <typename> typename UnitOfT_, AnyRatio RatioT_, bool TimesPiV_>
struct IsScale<Scale<UnitOfT_, RatioT_, TimesPiV_>> : std::true_type {};

}  // namespace internal

//! A scale of a unit that is not coherent, e.g. scales::degree (see Scale).
template <typename T>
concept AnyScale = internal::IsScale<T>::value;

namespace internal {

//! Rejects the conversion of integer values from or into another unit, whose factor is not an integer in general, e.g. pi / 180
//! for degrees, so that the conversion would truncate them: `static_assert(RequireFloatingPointConversion<ValueT_>::value)`. The
//! value is always true. The conversions of the units backends, e.g. wuzp_mp_units::fromQuantity(), check their values too.
template <typename ValueT_>
struct RequireFloatingPointConversion {
  static_assert(std::is_floating_point_v<ValueT_>,
                "Conversions between units need floating-point values: their factors are not integers in general.");
  static constexpr bool value = true;
};

//! Rejects the conversion of a quantity of a units library, e.g. by wuzp_mp_units::fromQuantity(), into quantities or a tensor
//! with more than one element, whose units it would not check: `static_assert(RequireSingleElement<UnitsT_>::value)`. The value
//! is always true.
template <typename UnitsT_>
struct RequireSingleElement {
  static_assert(Rows<UnitsT_>::value * Cols<UnitsT_>::value == 1,
                "fromQuantity converts one quantity: build vectors with fromUnit, or from converted quantities.");
  static constexpr bool value = true;
};

//! Rejects the conversion of quantities whose elements do not all have the coherent unit of the scale, e.g. of lengths in
//! degrees: `static_assert(RequireUnitOfScale<UnitsT_, ScaleT_, ValueT_>::value)`. The value is always true.
template <typename UnitsT_, typename ScaleT_, typename ValueT_>
struct RequireUnitOfScale {
  static_assert(std::is_same_v<UnitsT_, TypeMatrix<Rows<UnitsT_>::value, Cols<UnitsT_>::value,
                                                   typename ScaleT_::template UnitT<AccessUnits<AccessImplementation<ValueT_>>>>>,
                "Units do not match: every element must have the coherent unit of the scale, e.g. an angle for degrees.");
  static constexpr bool value = true;
};

}  // namespace internal

/**
 * The quantities or the tensor TargetT_ of values in the unit of a scale, e.g. a vector of angular velocities of the values of a
 * gyroscope in degrees per second, `fromUnit<AngularVelocityVector3<ValueMatrix, double, Imu>>(values, scales::degreePerSecond)`,
 * or the angle of 90 degrees, `fromUnit<QuantityD<Angle>>(90.0, scales::degree)`. Every element of TargetT_ must have the
 * coherent unit of the scale, e.g. an angular velocity for degrees per second, which is checked at compile time, and its values
 * must be floating point values. The values in the scale are a value for a single element, or values of the value matrix backend
 * of TargetT_ with its size, and are converted into its values like by its constructor, e.g. int into double values. Each value
 * in the scale is multiplied by the numerator of the factor of the scale and divided by its denominator (see Scale), once, where
 * the values enter wuzp.
 */
template <AnyQuantitiesOrTensor TargetT_, typename ValuesInScaleT_, AnyScale ScaleT_>
auto fromUnit(const ValuesInScaleT_& values, ScaleT_ /*scale*/) {
  using ValueT = typename TargetT_::ValueT;
  static_assert(internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(internal::RequireUnitOfScale<typename TargetT_::UnitsT, ScaleT_, ValueT>::value);
  return TargetT_(typename TargetT_::ValuesT(values).cwiseFunction(
      [](const ValueT value) { return value * ScaleT_::template numerator<ValueT> / ScaleT_::template denominator<ValueT>; }));
}

/**
 * The values of quantities or a tensor in the unit of a scale, e.g. the value of an angle in degrees,
 * `toUnit(jointAngle, scales::degree)`, the inverse of fromUnit(): a value, e.g. a double, for a single element, and the values
 * of the value matrix backend otherwise, e.g. wuzp_eigen::ValueMatrix<double, 3, 1> for a vector. Every element must have the
 * coherent unit of the scale, which is checked at compile time, and the values must be floating point values. Each value is
 * multiplied by the denominator of the factor of the scale and divided by its numerator (see Scale), once, where the values leave
 * wuzp.
 */
template <AnyQuantitiesOrTensor ObjectT_, AnyScale ScaleT_>
auto toUnit(const ObjectT_& object, ScaleT_ /*scale*/) {
  using ValueT = typename ObjectT_::ValueT;
  static_assert(internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(internal::RequireUnitOfScale<typename ObjectT_::UnitsT, ScaleT_, ValueT>::value);
  auto values = object.getValues().cwiseFunction(
      [](const ValueT value) { return value * ScaleT_::template denominator<ValueT> / ScaleT_::template numerator<ValueT>; });
  if constexpr (Dimension<typename ObjectT_::ValuesT>::value == 0) {
    return values.get();
  } else {
    return values;
  }
}

//! @}

}  // namespace wuzp
