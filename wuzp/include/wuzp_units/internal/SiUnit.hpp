#pragma once

#include "wuzp/core/Integer.hpp"
#include "wuzp/core/Rational.hpp"
#include "wuzp/core/internal/rational_operations.hpp"
#include "wuzp/core/traits.hpp"

namespace wuzp_units {
namespace internal {

// The base units of the SI with their symbols as names, raised to a reduced rational power: s<-2> is 1/s^2 and m<1, 2> is
// m^(1/2). The divisor is only given if it is not one, rather than as a default argument, which GCC prints.
template <int... ExponentV_>
struct kg;
template <int... ExponentV_>
struct m;
template <int... ExponentV_>
struct s;
template <int... ExponentV_>
struct A;
template <int... ExponentV_>
struct K;
template <int... ExponentV_>
struct mol;
template <int... ExponentV_>
struct cd;

/**
 * A unit as the product of powers of base units, e.g. SiUnit<kg<1>, m<1>, s<-2>> for the newton and SiUnit<> for one. This is the
 * type that compilers print in their errors, so it only consists of what a reader needs. The base units are in the order above
 * and those with a zero exponent are left out, so that equal units have the same type: use SiUnitFromExponents to get it.
 */
template <typename... BaseUnitPowersT_>
struct SiUnit;

//! The exponents of the seven base units as Rationals, in the order of wuzp_units::UnitImpl, for the arithmetic of the units.
template <typename TimeT_, typename LengthT_, typename MassT_, typename ElectricCurrentT_, typename ThermodynamicTemperatureT_,
          typename AmountOfSubstanceT_, typename LuminousIntensityT_>
struct Exponents;

//! Multiplies a SiUnit by the power of a base unit that comes after its own ones, in `type`.
template <typename SiUnitT_, template <int...> typename BaseUnitT_, typename ExponentT_>
struct AppendBaseUnit;
template <typename... BaseUnitPowersT_, template <int...> typename BaseUnitT_, int DividendV_, int DivisorV_>
struct AppendBaseUnit<SiUnit<BaseUnitPowersT_...>, BaseUnitT_, wuzp::internal::ReducedRational<DividendV_, DivisorV_>> {
  using type = SiUnit<BaseUnitPowersT_..., BaseUnitT_<DividendV_, DivisorV_>>;
};
template <typename... BaseUnitPowersT_, template <int...> typename BaseUnitT_, int DividendV_>
struct AppendBaseUnit<SiUnit<BaseUnitPowersT_...>, BaseUnitT_, wuzp::internal::ReducedRational<DividendV_, 1>> {
  using type = SiUnit<BaseUnitPowersT_..., BaseUnitT_<DividendV_>>;
};
template <typename... BaseUnitPowersT_, template <int...> typename BaseUnitT_>
struct AppendBaseUnit<SiUnit<BaseUnitPowersT_...>, BaseUnitT_, wuzp::internal::ReducedRational<0, 1>> {
  using type = SiUnit<BaseUnitPowersT_...>;
};

//! The SiUnit with the given Exponents, in `type`.
template <typename ExponentsT_>
struct SiUnitFromExponents;
template <typename TimeT_, typename LengthT_, typename MassT_, typename ElectricCurrentT_, typename ThermodynamicTemperatureT_,
          typename AmountOfSubstanceT_, typename LuminousIntensityT_>
struct SiUnitFromExponents<
    Exponents<TimeT_, LengthT_, MassT_, ElectricCurrentT_, ThermodynamicTemperatureT_, AmountOfSubstanceT_, LuminousIntensityT_>> {
 private:
  using MassUnitT = typename AppendBaseUnit<SiUnit<>, kg, MassT_>::type;
  using LengthUnitT = typename AppendBaseUnit<MassUnitT, m, LengthT_>::type;
  using TimeUnitT = typename AppendBaseUnit<LengthUnitT, s, TimeT_>::type;
  using ElectricCurrentUnitT = typename AppendBaseUnit<TimeUnitT, A, ElectricCurrentT_>::type;
  using ThermodynamicTemperatureUnitT = typename AppendBaseUnit<ElectricCurrentUnitT, K, ThermodynamicTemperatureT_>::type;
  using AmountOfSubstanceUnitT = typename AppendBaseUnit<ThermodynamicTemperatureUnitT, mol, AmountOfSubstanceT_>::type;

 public:
  using type = typename AppendBaseUnit<AmountOfSubstanceUnitT, cd, LuminousIntensityT_>::type;
};

//! The exponent of a base unit in the given powers of base units, in `type`: zero if it is not among them.
template <template <int...> typename BaseUnitT_, typename... BaseUnitPowersT_>
struct ExponentOf {
  using type = wuzp::Integer<0>;
};
template <template <int...> typename BaseUnitT_, typename BaseUnitPowerT_, typename... BaseUnitPowersT_>
struct ExponentOf<BaseUnitT_, BaseUnitPowerT_, BaseUnitPowersT_...> : ExponentOf<BaseUnitT_, BaseUnitPowersT_...> {};
template <template <int...> typename BaseUnitT_, int DividendV_, typename... BaseUnitPowersT_>
struct ExponentOf<BaseUnitT_, BaseUnitT_<DividendV_>, BaseUnitPowersT_...> {
  using type = wuzp::Integer<DividendV_>;
};
template <template <int...> typename BaseUnitT_, int DividendV_, int DivisorV_, typename... BaseUnitPowersT_>
struct ExponentOf<BaseUnitT_, BaseUnitT_<DividendV_, DivisorV_>, BaseUnitPowersT_...> {
  using type = wuzp::Rational<DividendV_, DivisorV_>;
};

//! The Exponents of the SiUnit with the given powers of base units: the inverse of SiUnitFromExponents.
template <typename... BaseUnitPowersT_>
using ExponentsOf = Exponents<typename ExponentOf<s, BaseUnitPowersT_...>::type, typename ExponentOf<m, BaseUnitPowersT_...>::type,
                              typename ExponentOf<kg, BaseUnitPowersT_...>::type, typename ExponentOf<A, BaseUnitPowersT_...>::type,
                              typename ExponentOf<K, BaseUnitPowersT_...>::type, typename ExponentOf<mol, BaseUnitPowersT_...>::type,
                              typename ExponentOf<cd, BaseUnitPowersT_...>::type>;

//! The SiUnit whose exponents are the results of OperationT_, a trait of rationals such as wuzp::Sum, for each pair of
//! the Exponents, in `type`.
template <template <typename...> typename OperationT_, typename ExponentsLhsT_, typename ExponentsRhsT_>
struct CombineExponents;
template <template <typename...> typename OperationT_, typename... ExponentsLhsT_, typename... ExponentsRhsT_>
struct CombineExponents<OperationT_, Exponents<ExponentsLhsT_...>, Exponents<ExponentsRhsT_...>> {
  using type = typename SiUnitFromExponents<Exponents<typename OperationT_<ExponentsLhsT_, ExponentsRhsT_>::type...>>::type;
};

//! The SiUnit with the Exponents multiplied by ExponentT_, a Rational, i.e. a power of the unit, in `type`.
template <typename ExponentT_, typename ExponentsT_>
struct ScaleExponents;
template <typename ExponentT_, typename... ExponentsT_>
struct ScaleExponents<ExponentT_, Exponents<ExponentsT_...>> {
  using type = typename SiUnitFromExponents<Exponents<typename wuzp::Product<ExponentT_, ExponentsT_>::type...>>::type;
};

}  // namespace internal
}  // namespace wuzp_units
