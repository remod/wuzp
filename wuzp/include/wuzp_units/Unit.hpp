#pragma once

#include "wuzp/core/Integer.hpp"
#include "wuzp/core/Rational.hpp"
#include "wuzp/core/Unit.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp_units/internal/SiUnit.hpp"

namespace wuzp_units {

//! \addtogroup quantities_and_units
//! @{

//! A unit, given by the rational exponents of the seven SI base units, in the order time, length, mass, electric current,
//! thermodynamic temperature, amount of substance and luminous intensity, e.g. wuzp::Unit<UnitImpl<...>> with seven Rationals.
//! Compilers print it as the product of its base units, e.g. SiUnit<kg<1>, m<1>, s<-2>> for a force.
template <typename... ExponentsT_>
using UnitImpl = typename internal::SiUnitFromExponents<internal::Exponents<ExponentsT_...>>::type;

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

template <typename... BaseUnitPowersLhsT_, typename... BaseUnitPowersRhsT_>
struct Product<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersLhsT_...>>, Unit<wuzp_units::internal::SiUnit<BaseUnitPowersRhsT_...>>> {
  using type = Unit<typename wuzp_units::internal::CombineExponents<Sum, wuzp_units::internal::ExponentsOf<BaseUnitPowersLhsT_...>,
                                                                    wuzp_units::internal::ExponentsOf<BaseUnitPowersRhsT_...>>::type>;
};

template <typename... BaseUnitPowersLhsT_, typename... BaseUnitPowersRhsT_>
struct Division<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersLhsT_...>>, Unit<wuzp_units::internal::SiUnit<BaseUnitPowersRhsT_...>>> {
  using type = Unit<typename wuzp_units::internal::CombineExponents<Difference, wuzp_units::internal::ExponentsOf<BaseUnitPowersLhsT_...>,
                                                                    wuzp_units::internal::ExponentsOf<BaseUnitPowersRhsT_...>>::type>;
};

template <typename... BaseUnitPowersT_, typename ExponentT_>
struct Power<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersT_...>>, ExponentT_> {
  using type =
      Unit<typename wuzp_units::internal::ScaleExponents<ExponentT_, wuzp_units::internal::ExponentsOf<BaseUnitPowersT_...>>::type>;
};

template <typename... BaseUnitPowersT_>
struct Identity<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersT_...>>> {
  using type = Unit<wuzp_units::internal::SiUnit<>>;
};

template <typename... BaseUnitPowersT_>
struct Inverse<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersT_...>>> {
  using type = typename Power<Unit<wuzp_units::internal::SiUnit<BaseUnitPowersT_...>>, Integer<-1>>::type;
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
