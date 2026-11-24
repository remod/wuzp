#pragma once

#include "wuzp/core/Integer.hpp"
#include "wuzp/core/Rational.hpp"
#include "wuzp/core/Unit.hpp"
#include "wuzp/core/traits.hpp"

namespace wuzp_units {

//! \addtogroup quantities_and_units
//! @{

//! A unit, given by the rational exponents of the seven SI base units.
template <typename TimeT_, typename LengthT_, typename MassT_, typename ElectricCurrentT_, typename ThermodynamicTemperatureT_,
          typename AmountOfSubstanceT_, typename LuminousIntensityT_>
struct UnitImpl;

//! The UnitImpl with integer exponents of the seven SI base units, e.g. wuzp::Unit<CreateIntegerUnitImpl<-2, -1, 1, 0, 0, 0, 0>>
//! for pressures, kg / (m s^2).
template <int TimeV_, int LengthV_, int MassV_, int ElectricCurrentV_, int ThermodynamicTemperatureV_, int AmountOfSubstanceV_,
          int LuminousIntensityV_>
using CreateIntegerUnitImpl =
    UnitImpl<wuzp::Integer<TimeV_>, wuzp::Integer<LengthV_>, wuzp::Integer<MassV_>, wuzp::Integer<ElectricCurrentV_>,
             wuzp::Integer<ThermodynamicTemperatureV_>, wuzp::Integer<AmountOfSubstanceV_>, wuzp::Integer<LuminousIntensityV_>>;

//! The unit of acceleration, m/s^2.
using Acceleration = wuzp::Unit<CreateIntegerUnitImpl<-2, 1, 0, 0, 0, 0, 0>>;
//! The unit of angles, rad, which is dimensionless (see "Angles are dimensionless" in \design{angles-are-dimensionless}): the
//! type of Dimensionless.
using Angle = wuzp::Unit<CreateIntegerUnitImpl<0, 0, 0, 0, 0, 0, 0>>;
//! The unit of angular acceleration, rad/s^2 = 1/s^2.
using AngularAcceleration = wuzp::Unit<CreateIntegerUnitImpl<-2, 0, 0, 0, 0, 0, 0>>;
//! The unit of angular velocity, rad/s = 1/s, the type of Frequency.
using AngularVelocity = wuzp::Unit<CreateIntegerUnitImpl<-1, 0, 0, 0, 0, 0, 0>>;
//! The unit of area, m^2.
using Area = wuzp::Unit<CreateIntegerUnitImpl<0, 2, 0, 0, 0, 0, 0>>;
//! The unit of dimensionless quantities, 1.
using Dimensionless = wuzp::Unit<CreateIntegerUnitImpl<0, 0, 0, 0, 0, 0, 0>>;
//! The unit of energy, J = kg m^2/s^2.
using Energy = wuzp::Unit<CreateIntegerUnitImpl<-2, 2, 1, 0, 0, 0, 0>>;
//! The unit of force, N = kg m/s^2.
using Force = wuzp::Unit<CreateIntegerUnitImpl<-2, 1, 1, 0, 0, 0, 0>>;
//! The unit of torque, N m, the type of Energy, so that the cross product of a length and a force is a torque.
using Torque = wuzp::Unit<CreateIntegerUnitImpl<-2, 2, 1, 0, 0, 0, 0>>;
//! The unit of frequency, Hz = 1/s.
using Frequency = wuzp::Unit<CreateIntegerUnitImpl<-1, 0, 0, 0, 0, 0, 0>>;
//! The unit of length, m.
using Length = wuzp::Unit<CreateIntegerUnitImpl<0, 1, 0, 0, 0, 0, 0>>;
//! The unit of mass, kg.
using Mass = wuzp::Unit<CreateIntegerUnitImpl<0, 0, 1, 0, 0, 0, 0>>;
//! The unit of time, s.
using Time = wuzp::Unit<CreateIntegerUnitImpl<1, 0, 0, 0, 0, 0, 0>>;
//! The unit of velocity, m/s.
using Velocity = wuzp::Unit<CreateIntegerUnitImpl<-1, 1, 0, 0, 0, 0, 0>>;
//! The unit of volume, m^3.
using Volume = wuzp::Unit<CreateIntegerUnitImpl<0, 3, 0, 0, 0, 0, 0>>;

//! @}

}  // namespace wuzp_units

namespace wuzp {

template <typename... ExponentsLhsT_, typename... ExponentsRhsT_>
struct Product<Unit<wuzp_units::UnitImpl<ExponentsLhsT_...>>, Unit<wuzp_units::UnitImpl<ExponentsRhsT_...>>> {
  using type = Unit<wuzp_units::UnitImpl<typename Sum<ExponentsLhsT_, ExponentsRhsT_>::type...>>;
};

template <typename... ExponentsLhsT_, typename... ExponentsRhsT_>
struct Division<Unit<wuzp_units::UnitImpl<ExponentsLhsT_...>>, Unit<wuzp_units::UnitImpl<ExponentsRhsT_...>>> {
  using type = Unit<wuzp_units::UnitImpl<typename Difference<ExponentsLhsT_, ExponentsRhsT_>::type...>>;
};

template <typename... ExponentsT_, typename ExponentT_>
struct Power<Unit<wuzp_units::UnitImpl<ExponentsT_...>>, ExponentT_> {
  using type = Unit<wuzp_units::UnitImpl<typename Product<ExponentT_, ExponentsT_>::type...>>;
};

template <typename... ExponentsT_>
struct Identity<Unit<wuzp_units::UnitImpl<ExponentsT_...>>> {
  using type = Unit<wuzp_units::CreateIntegerUnitImpl<0, 0, 0, 0, 0, 0, 0>>;
};

template <typename... ExponentsT_>
struct Inverse<Unit<wuzp_units::UnitImpl<ExponentsT_...>>> {
  using type = Unit<wuzp_units::UnitImpl<typename Negation<ExponentsT_>::type...>>;
};

template <typename ValueT_>
struct AccessUnits<AccessImplementation<ValueT_>> {
  using Acceleration = wuzp_units::Acceleration;
  using Angle = wuzp_units::Angle;
  using AngularAcceleration = wuzp_units::AngularAcceleration;
  using AngularVelocity = wuzp_units::AngularVelocity;
  using Area = wuzp_units::Area;
  using Dimensionless = wuzp_units::Dimensionless;
  using Energy = wuzp_units::Energy;
  using Force = wuzp_units::Force;
  using Frequency = wuzp_units::Frequency;
  using Length = wuzp_units::Length;
  using Mass = wuzp_units::Mass;
  using Time = wuzp_units::Time;
  using Torque = wuzp_units::Torque;
  using Velocity = wuzp_units::Velocity;
  using Volume = wuzp_units::Volume;
};

}  // namespace wuzp
