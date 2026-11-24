#pragma once

#include <boost/units/dimensionless_type.hpp>
#include <boost/units/operators.hpp>
#include <boost/units/static_rational.hpp>
#include <boost/units/systems/si.hpp>
#include <boost/units/unit.hpp>

#include "wuzp/core/Unit.hpp"
#include "wuzp/core/traits.hpp"

namespace wuzp_boost {

//! \addtogroup quantities_and_units
//! @{

// Angles are dimensionless in every units backend (see "Angles are dimensionless" in DESIGN.md), unlike Boost.Units'
// plane_angle: angular velocity is 1 / s, and torque is N m, the unit of energy.
//! The unit of acceleration, m/s^2.
using Acceleration = wuzp::Unit<boost::units::si::acceleration>;
//! The unit of angles, rad, which is dimensionless (see "Angles are dimensionless" in \design{angles-are-dimensionless}): the
//! type of Dimensionless.
using Angle = wuzp::Unit<boost::units::si::dimensionless>;
//! The unit of angular acceleration, rad/s^2 = 1/s^2.
using AngularAcceleration = wuzp::Unit<boost::units::divide_typeof_helper<boost::units::si::frequency, boost::units::si::time>::type>;
//! The unit of angular velocity, rad/s = 1/s, the type of Frequency.
using AngularVelocity = wuzp::Unit<boost::units::si::frequency>;
//! The unit of area, m^2.
using Area = wuzp::Unit<boost::units::si::area>;
//! The unit of dimensionless quantities, 1.
using Dimensionless = wuzp::Unit<boost::units::si::dimensionless>;
//! The unit of energy, J = kg m^2/s^2.
using Energy = wuzp::Unit<boost::units::si::energy>;
//! The unit of force, N = kg m/s^2.
using Force = wuzp::Unit<boost::units::si::force>;
//! The unit of torque, N m, the type of Energy, so that the cross product of a length and a force is a torque.
using Torque = wuzp::Unit<boost::units::si::energy>;
//! The unit of frequency, Hz = 1/s.
using Frequency = wuzp::Unit<boost::units::si::frequency>;
//! The unit of length, m.
using Length = wuzp::Unit<boost::units::si::length>;
//! The unit of mass, kg.
using Mass = wuzp::Unit<boost::units::si::mass>;
//! The unit of time, s.
using Time = wuzp::Unit<boost::units::si::time>;
//! The unit of velocity, m/s.
using Velocity = wuzp::Unit<boost::units::si::velocity>;
//! The unit of volume, m^3.
using Volume = wuzp::Unit<boost::units::si::volume>;

//! @}

}  // namespace wuzp_boost

namespace wuzp {

template <typename ImplementationLhsT_, typename ImplementationRhsT_>
struct Product<Unit<ImplementationLhsT_>, Unit<ImplementationRhsT_>> {
  using type = Unit<typename boost::units::multiply_typeof_helper<ImplementationLhsT_, ImplementationRhsT_>::type>;
};

template <typename ImplementationLhsT_, typename ImplementationRhsT_>
struct Division<Unit<ImplementationLhsT_>, Unit<ImplementationRhsT_>> {
  using type = Unit<typename boost::units::divide_typeof_helper<ImplementationLhsT_, ImplementationRhsT_>::type>;
};

template <typename ImplementationT_, typename ExponentT_>
struct Power<Unit<ImplementationT_>, ExponentT_> {
  using type =
      Unit<typename boost::units::power_typeof_helper<ImplementationT_,
                                                      boost::units::static_rational<ExponentT_::Dividend, ExponentT_::Divisor>>::type>;
};

template <typename DimensionT_, typename SystemT_>
struct Identity<Unit<boost::units::unit<DimensionT_, SystemT_>>> {
  using type = Unit<boost::units::unit<boost::units::dimensionless_type, SystemT_>>;
};

template <typename ImplementationT_>
struct Inverse<Unit<ImplementationT_>> {
  using type = Unit<typename boost::units::power_typeof_helper<ImplementationT_, boost::units::static_rational<-1>>::type>;
};

template <typename ValueT_>
struct AccessUnits<AccessImplementation<ValueT_>> {
  using Acceleration = wuzp_boost::Acceleration;
  using Angle = wuzp_boost::Angle;
  using AngularAcceleration = wuzp_boost::AngularAcceleration;
  using AngularVelocity = wuzp_boost::AngularVelocity;
  using Area = wuzp_boost::Area;
  using Dimensionless = wuzp_boost::Dimensionless;
  using Energy = wuzp_boost::Energy;
  using Force = wuzp_boost::Force;
  using Frequency = wuzp_boost::Frequency;
  using Length = wuzp_boost::Length;
  using Mass = wuzp_boost::Mass;
  using Time = wuzp_boost::Time;
  using Torque = wuzp_boost::Torque;
  using Velocity = wuzp_boost::Velocity;
  using Volume = wuzp_boost::Volume;
};

}  // namespace wuzp
