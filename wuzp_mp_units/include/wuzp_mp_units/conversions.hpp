#pragma once

#include <type_traits>

#include <mp-units/framework.h>

#include "wuzp/core/Quantity.hpp"
#include "wuzp/core/Scale.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp_mp_units/Unit.hpp"

// Conversions of the quantities of mp-units in any of its units, e.g. degrees or millimetres, from and into the quantities of
// wuzp, which only uses coherent SI units inside (see wuzp/core/Scale.hpp and "Coherent units inside, conversions at the
// boundary" in DESIGN.md). mp-units converts the values itself, so that code that uses mp-units keeps its units at the boundary
// (https://mpusz.github.io/mp-units/latest/users_guide/framework_basics/value_conversions/).

namespace wuzp_mp_units {

//! \addtogroup unit_conversions
//! @{

namespace internal {

//! Whether mp-units converts the quantity QuantityT_ of mp-units into the unit UnitT_ of wuzp, e.g. a quantity in degrees into
//! an angle, with numerical_value_in().
template <typename QuantityT_, typename UnitT_>
concept ConvertibleInto = requires(const QuantityT_& quantity) { quantity.numerical_value_in(typename UnitT_::ImplementationT{}); };

}  // namespace internal

/**
 * The quantities or the tensor TargetT_ of a single element, e.g. wuzp_eigen::QuantityD<Angle>, of a quantity of mp-units in
 * any unit that mp-units converts into the unit of the element, e.g. `fromQuantity<QuantityD<Angle>>(90.0 * si::degree)`: mp-units
 * computes the value in the coherent unit of wuzp with numerical_value_in(), e.g. the angle in radians, since angles are
 * dimensionless in wuzp (see "Angles are dimensionless" in \design{angles-are-dimensionless}). So Hz and rad/s are the same unit in wuzp,
 * and a quantity in Hz converts into an angular velocity of the same value in rad/s, without the factor of 2 pi between them. The quantity
 * and TargetT_ must have floating point values, like the conversions of the core (see fromUnit()), and the conversion is computed in
 * their common type, e.g. in double for a quantity of float and double values: a quantity whose value would narrow into the value
 * type of TargetT_, e.g. a quantity of double values into float values, is rejected, like by the constructors (see
 * wuzp::internal::isConvertedToValueType). A vector is built with fromUnit(), or from its converted quantities.
 *
 * A quantity of mp-units is a difference, e.g. a temperature difference of 20 degrees Celsius is one of 20 K, so a quantity in a unit with
 * an offset, e.g. the degree Celsius, converts as a difference. An absolute value in such a unit, e.g. a temperature of 20 degrees Celsius,
 * is a quantity point of mp-units, which this function does not take: convert it into the quantity from the origin that the target means
 * first, e.g. `point.quantity_from(mp_units::si::absolute_zero)` for a temperature from absolute zero
 * (https://mpusz.github.io/mp-units/latest/users_guide/framework_basics/the_affine_space/).
 */
template <wuzp::AnyQuantitiesOrTensor TargetT_, auto ReferenceV_, typename RepT_>
auto fromQuantity(const mp_units::quantity<ReferenceV_, RepT_>& quantity) {
  using ValueT = typename TargetT_::ValueT;
  using UnitT = typename wuzp::Element<typename TargetT_::UnitsT, 0, 0>::type;
  static_assert(wuzp::internal::RequireSingleElement<typename TargetT_::UnitsT>::value);
  static_assert(wuzp::internal::RequireFloatingPointConversion<RepT_>::value &&
                wuzp::internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(internal::ConvertibleInto<mp_units::quantity<ReferenceV_, RepT_>, UnitT>,
                "Units do not match: mp-units cannot convert the quantity into the unit of the target.");
  return TargetT_(mp_units::value_cast<std::common_type_t<RepT_, ValueT>>(quantity).numerical_value_in(typename UnitT::ImplementationT{}));
}

/**
 * The quantity of mp-units in the unit `unit` of mp-units of a quantity of wuzp, e.g. `toQuantity(angle, si::degree)` for an
 * angle in degrees: mp-units converts the quantity in the coherent unit of wuzp into `unit`, which must have the same dimension,
 * where angles are dimensionless, so that e.g. an angular velocity in rad/s converts into the same value in Hz (see
 * fromQuantity()). The quantity must have floating point values. The result is a quantity, i.e. a difference, also in a unit with
 * an offset, e.g. the degree Celsius (see fromQuantity()). So it takes a quantity of wuzp, not a tensor: converting a point, e.g. a
 * time point, into a difference would lose that it is a point, so its components are converted explicitly, as the difference
 * from the origin of its coordinate system, e.g. `toQuantity(timePoint.getQuantity(), si::minute)`. fromQuantity() builds tensors of a
 * single element, also points, since the target type states the meaning of the difference, e.g. a time point that far from its epoch.
 */
template <typename ValuesT_, typename UnitT_, mp_units::Unit MpUnitsUnitT_>
auto toQuantity(const wuzp::Quantity<ValuesT_, UnitT_>& quantity, MpUnitsUnitT_ /*unit*/) {
  using ValueT = typename ValuesT_::ValueT;
  using CoherentQuantityT = mp_units::quantity<typename UnitT_::ImplementationT{}, ValueT>;
  using QuantityT = mp_units::quantity<MpUnitsUnitT_{}, ValueT>;
  static_assert(wuzp::internal::RequireFloatingPointConversion<ValueT>::value);
  static_assert(std::is_constructible_v<QuantityT, CoherentQuantityT>,
                "Units do not match: mp-units cannot convert the quantity into the unit.");
  return QuantityT(quantity.getValue() * typename UnitT_::ImplementationT{});
}

//! @}

}  // namespace wuzp_mp_units
