#pragma once

#include <type_traits>

#include <boost/units/dim.hpp>
#include <boost/units/dimension.hpp>
#include <boost/units/dimensionless_type.hpp>
#include <boost/units/is_unit.hpp>
#include <boost/units/physical_dimensions/plane_angle.hpp>
#include <boost/units/quantity.hpp>
#include <boost/units/systems/si.hpp>
#include <boost/units/unit.hpp>

#include "wuzp/core/Quantity.hpp"
#include "wuzp/core/Scale.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/Unit.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp_boost/Unit.hpp"

// Conversions of the quantities of Boost.Units in any of its units, e.g. degrees or centimetres, from and into the quantities of
// wuzp, which only uses coherent SI units inside (see wuzp/core/Scale.hpp and "Coherent units inside, conversions at the
// boundary" in DESIGN.md). Boost.Units converts the values itself, with the explicit conversion of its quantities between units
// of the same dimension, into and from the SI unit of their dimension
// (https://www.boost.org/doc/libs/release/doc/html/boost_units/Quantities.html#boost_units.Quantities.Quantity_Construction_and_Conversion),
// so that code that uses Boost.Units keeps its units at the boundary.

namespace wuzp_boost {

//! \addtogroup unit_conversions
//! @{

namespace internal {

//! The dimension DimensionT_ of Boost.Units without the plane angle, which is a base dimension in Boost.Units, but dimensionless
//! in wuzp (see "Angles are dimensionless" in \design{angles-are-dimensionless}), e.g. 1 / time for degrees per second. A dimension of
//! Boost.Units is a list of the powers of its base dimensions, or dimensionless_type if it has none.
template <typename DimensionT_>
struct WithoutPlaneAngle;
template <>
struct WithoutPlaneAngle<boost::units::dimensionless_type> {
  using type = boost::units::dimensionless_type;
};
template <typename ExponentT_, typename TailT_>
struct WithoutPlaneAngle<boost::units::list<boost::units::dim<boost::units::plane_angle_base_dimension, ExponentT_>, TailT_>> {
  using type = typename WithoutPlaneAngle<TailT_>::type;
};
template <typename HeadT_, typename TailT_>
struct WithoutPlaneAngle<boost::units::list<HeadT_, TailT_>> {
  using type = boost::units::list<HeadT_, typename WithoutPlaneAngle<TailT_>::type>;
};

//! The SI unit of Boost.Units with the dimension of the unit UnitT_ of Boost.Units, e.g. the radian for the degree.
template <typename UnitT_>
using SiUnit = boost::units::unit<typename UnitT_::dimension_type, boost::units::si::system>;

//! The unit of wuzp with the dimension of the unit UnitT_ of Boost.Units, where angles are dimensionless, e.g. 1 / s for degrees
//! per second.
template <typename UnitT_>
using UnitOf = wuzp::Unit<boost::units::unit<typename WithoutPlaneAngle<typename UnitT_::dimension_type>::type, boost::units::si::system>>;

}  // namespace internal

/**
 * The quantities or the tensor TargetT_ of a single element, e.g. wuzp_eigen::QuantityD<Angle>, of a quantity of Boost.Units in
 * any unit with the dimension of the element, e.g. `fromQuantity<QuantityD<Angle>>(90.0 * boost::units::degree::degrees)`:
 * Boost.Units converts it into the SI unit of its dimension, whose value is that in the coherent unit of wuzp, e.g. the angle in
 * radians, since angles are dimensionless in wuzp (see "Angles are dimensionless" in \design{angles-are-dimensionless}). So Hz and rad/s
 * are the same unit in wuzp, and a quantity in Hz converts into an angular velocity of the same value in rad/s, without the factor of 2 pi
 * between them. The quantity and TargetT_ must have floating point values, like the conversions of the core (see fromUnit()):
 * Boost.Units would truncate integers. The conversion is computed in their common type, e.g. in double for a quantity of float
 * and double values: a quantity whose value would narrow into the value type of TargetT_, e.g. a quantity of double values
 * into float values, is rejected, like by the constructors (see wuzp::internal::isConvertedToValueType). Boost.Units converts degrees with
 * 2 pi rounded to 6.28318530718 (boost/units/base_units/angle/degree.hpp), which is accurate to a relative 1e-13, while
 * wuzp::scales::degree uses pi in the precision of the value type. A vector is built with fromUnit(), or from its converted quantities.
 *
 * A quantity of Boost.Units is a difference, e.g. a temperature difference of 20 degrees Celsius is one of 20 K, so a quantity in
 * a unit with an offset, e.g. the degree Celsius, converts as a difference. An absolute value in such a unit, e.g. a temperature
 * of 20 degrees Celsius, is a quantity of an absolute<> unit of Boost.Units, which this function does not take: convert it into
 * the quantity from the origin that the target means first, e.g. into an absolute<> temperature in kelvin, whose value is that
 * from absolute zero
 * (https://www.boost.org/doc/libs/release/doc/html/boost_units/Examples.html#boost_units.Examples.AbsoluteRelativeTemperatureExample).
 */
template <wuzp::AnyQuantitiesOrTensor TargetT_, typename UnitT_, typename RepT_>
  requires(boost::units::is_unit<UnitT_>::value)
auto fromQuantity(const boost::units::quantity<UnitT_, RepT_>& quantity) {
  using ValueT = typename TargetT_::ValueT;
  using ConversionT = std::common_type_t<RepT_, ValueT>;
  static_assert(wuzp::internal::RequireSingleElement<typename TargetT_::UnitsT>::value);
  static_assert(wuzp::internal::RequireFloatingPointConversion<RepT_>::value &&
                wuzp::internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(std::is_same_v<internal::UnitOf<UnitT_>, typename wuzp::Element<typename TargetT_::UnitsT, 0, 0>::type>,
                "Units do not match: the dimension of the quantity of Boost.Units is not that of the target, where angles are "
                "dimensionless.");
  const auto converted = boost::units::quantity<UnitT_, ConversionT>::from_value(static_cast<ConversionT>(quantity.value()));
  return TargetT_(boost::units::quantity<internal::SiUnit<UnitT_>, ConversionT>(converted).value());
}

/**
 * The quantity of Boost.Units in the unit `unit` of Boost.Units of a quantity of wuzp, e.g.
 * `toQuantity(angle, boost::units::degree::degrees)` for an angle in degrees: Boost.Units converts the quantity in the SI unit of
 * the dimension of `unit` into `unit`, which must have the dimension of the quantity, where angles are dimensionless (see
 * fromQuantity()). The quantity must have floating point values. The result is a quantity, i.e. a difference, also in a unit with
 * an offset, e.g. the degree Celsius (see fromQuantity()). So it takes a quantity of wuzp, not a tensor: converting a point, e.g. a
 * time point, into a difference would lose that it is a point, so its components are converted explicitly, as the difference
 * from the origin of its coordinate system, e.g. `toQuantity(timePoint.getQuantity(), minute)`. fromQuantity() builds tensors of a single
 * element, also points, since the target type states the meaning of the difference, e.g. a time point that far from its epoch.
 */
template <typename ValuesT_, typename UnitT_, typename DimensionT_, typename SystemT_>
auto toQuantity(const wuzp::Quantity<ValuesT_, UnitT_>& quantity, boost::units::unit<DimensionT_, SystemT_> /*unit*/) {
  using ValueT = typename ValuesT_::ValueT;
  using BoostUnitT = boost::units::unit<DimensionT_, SystemT_>;
  static_assert(wuzp::internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(std::is_same_v<internal::UnitOf<BoostUnitT>, UnitT_>,
                "Units do not match: the dimension of the unit of Boost.Units is not that of the quantity, where angles are "
                "dimensionless.");
  return boost::units::quantity<BoostUnitT, ValueT>(
      boost::units::quantity<internal::SiUnit<BoostUnitT>, ValueT>::from_value(quantity.getValue()));
}

//! @}

}  // namespace wuzp_boost
