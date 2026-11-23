#include <numbers>
#include <ratio>
#include <type_traits>

#include <gtest/gtest.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Scale.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/TypeMatrix.hpp"

#include "coordinate_systems.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"

// mp-units and Boost.Units convert their own quantities, so their conversions are only tested with their units backends (see
// the end of this file). wuzp's own units and the archetype have no quantities of their own.
#if UNITS_IMPLEMENTATION == UNITS_IMPLEMENTATION_MP_UNITS
#include <mp-units/systems/si.h>

#include "wuzp_mp_units/conversions.hpp"
#elif UNITS_IMPLEMENTATION == UNITS_IMPLEMENTATION_BOOST
#include <boost/units/base_units/metric/minute.hpp>
#include <boost/units/quantity.hpp>
#include <boost/units/systems/angle/degrees.hpp>
#include <boost/units/systems/cgs.hpp>
#include <boost/units/systems/si.hpp>
#include <boost/units/systems/si/prefixes.hpp>

#include "wuzp_boost/conversions.hpp"
#endif

using namespace wuzp;  // NOLINT

namespace {

constexpr double pi = std::numbers::pi;

using AngularVelocityInA = AngularVelocityVector3<ValueMatrix, double, CoordinateSystemA>;
using PositionInA = PositionPoint3<ValueMatrix, double, CoordinateSystemA>;
using TimePointInA = TimePoint<ValueMatrix, double, CoordinateSystemA>;

}  // namespace

TEST(TestScale, FromUnitOfQuantity) {  // NOLINT
  // The SI prefixes, the minute, the hour and the kilometre per hour have rational factors, which convert these values exactly.
  EXPECT_EQ(fromUnit<QuantityD<Length>>(1500.0, scales::millimetre), QuantityD<Length>{1.5});
  EXPECT_EQ(fromUnit<QuantityD<Length>>(150.0, scales::centimetre), QuantityD<Length>{1.5});
  EXPECT_EQ(fromUnit<QuantityD<Length>>(1.5, scales::kilometre), QuantityD<Length>{1500.0});
  EXPECT_EQ(fromUnit<QuantityD<Mass>>(500.0, scales::gram), QuantityD<Mass>{0.5});
  EXPECT_EQ(fromUnit<QuantityD<Time>>(2.0, scales::minute), QuantityD<Time>{120.0});
  EXPECT_EQ(fromUnit<QuantityD<Time>>(1.5, scales::hour), QuantityD<Time>{5400.0});
  EXPECT_EQ(fromUnit<QuantityD<Velocity>>(36.0, scales::kilometrePerHour), QuantityD<Velocity>{10.0});
  // The factors of angles have pi, which is rounded. Angles are dimensionless, in radians.
  EXPECT_TRUE(fromUnit<QuantityD<Angle>>(90.0, scales::degree).isApprox(QuantityD<Angle>{pi / 2.0}, 1e-15));
  EXPECT_TRUE(fromUnit<QuantityD<Angle>>(0.25, scales::turn).isApprox(QuantityD<Angle>{pi / 2.0}, 1e-15));
  EXPECT_TRUE(fromUnit<QuantityD<AngularVelocity>>(-90.0, scales::degreePerSecond).isApprox(QuantityD<AngularVelocity>{-pi / 2.0}, 1e-15));
  // A revolution per minute is an angular velocity of 2 pi / 60 rad/s, not a frequency of 1/60 Hz.
  EXPECT_TRUE(
      fromUnit<QuantityD<AngularVelocity>>(60.0, scales::revolutionPerMinute).isApprox(QuantityD<AngularVelocity>{2.0 * pi}, 1e-15));
}

TEST(TestScale, FromUnitConvertsValuesIntoValueType) {  // NOLINT
  // Like the constructor of quantities, fromUnit() converts an int into the double values.
  EXPECT_EQ(fromUnit<QuantityD<Time>>(2, scales::minute), QuantityD<Time>{120.0});
  EXPECT_TRUE(fromUnit<QuantityF<Angle>>(90.0F, scales::degree).isApprox(QuantityF<Angle>{std::numbers::pi_v<float> / 2.0F}, 1e-6F));
}

TEST(TestScale, FromUnitOfVector) {  // NOLINT
  // E.g. the angular velocities of a gyroscope in degrees per second.
  const AngularVelocityInA angularVelocity =
      fromUnit<AngularVelocityInA>(ValueMatrix<double, 3, 1>{90.0, -180.0, 360.0}, scales::degreePerSecond);
  EXPECT_TRUE(angularVelocity.isApprox(AngularVelocityInA{pi / 2.0, -pi, 2.0 * pi}, 1e-15));
}

TEST(TestScale, FromUnitOfPoint) {  // NOLINT
  // E.g. a point of a CAD file in millimetres: a scale keeps the origin.
  const PositionInA position = fromUnit<PositionInA>(ValueMatrix<double, 3, 1>{1500.0, -250.0, 0.0}, scales::millimetre);
  EXPECT_EQ(position, (PositionInA{1.5, -0.25, 0.0}));
  const TimePointInA timePoint = fromUnit<TimePointInA>(2.0, scales::minute);
  EXPECT_EQ(timePoint, TimePointInA{120.0});
}

TEST(TestScale, FromUnitOfMatrix) {  // NOLINT
  using LengthMatrix = Quantities<ValueMatrix<double, 2, 3>, TypeMatrix<2, 3, Length>>;
  const LengthMatrix lengths = fromUnit<LengthMatrix>(ValueMatrix<double, 2, 3>{100.0, 150.0, -50.0, 0.0, 1.0, 1000.0}, scales::centimetre);
  EXPECT_EQ(lengths, (LengthMatrix{1.0, 1.5, -0.5, 0.0, 0.01, 10.0}));
}

TEST(TestScale, FromUnitOfHeterogeneousQuantities) {  // NOLINT
  // A scale converts values of its unit only, so quantities of different units, e.g. a planar pose in millimetres and degrees,
  // are built from their converted quantities.
  using Pose = Quantities<ValueMatrix<double, 3, 1>, TypeMatrix<3, 1, Length, Length, Angle>>;
  const Pose pose{fromUnit<QuantityD<Length>>(1500.0, scales::millimetre), fromUnit<QuantityD<Length>>(-250.0, scales::millimetre),
                  fromUnit<QuantityD<Angle>>(90.0, scales::degree)};
  EXPECT_TRUE(pose.isApprox(Pose{1.5, -0.25, pi / 2.0}, 1e-15));
}

TEST(TestScale, ToUnitOfQuantity) {  // NOLINT
  // The values of a single quantity are a value of the value type.
  static_assert(std::is_same_v<decltype(toUnit(QuantityD<Angle>{1.0}, scales::degree)), double>);
  EXPECT_EQ(toUnit(QuantityD<Length>{1.5}, scales::millimetre), 1500.0);
  EXPECT_EQ(toUnit(QuantityD<Length>{1.5}, scales::centimetre), 150.0);
  EXPECT_EQ(toUnit(QuantityD<Length>{1500.0}, scales::kilometre), 1.5);
  EXPECT_EQ(toUnit(QuantityD<Mass>{0.5}, scales::gram), 500.0);
  EXPECT_EQ(toUnit(QuantityD<Time>{120.0}, scales::minute), 2.0);
  EXPECT_EQ(toUnit(QuantityD<Time>{5400.0}, scales::hour), 1.5);
  EXPECT_EQ(toUnit(QuantityD<Velocity>{10.0}, scales::kilometrePerHour), 36.0);
  EXPECT_NEAR(toUnit(QuantityD<Angle>{pi / 2.0}, scales::degree), 90.0, 1e-13);
  EXPECT_NEAR(toUnit(QuantityD<Angle>{pi / 2.0}, scales::turn), 0.25, 1e-15);
  EXPECT_NEAR(toUnit(QuantityD<AngularVelocity>{-pi / 2.0}, scales::degreePerSecond), -90.0, 1e-13);
  EXPECT_NEAR(toUnit(QuantityD<AngularVelocity>{2.0 * pi}, scales::revolutionPerMinute), 60.0, 1e-13);
  EXPECT_EQ(toUnit(TimePointInA{120.0}, scales::minute), 2.0);
}

TEST(TestScale, ToUnitOfVector) {  // NOLINT
  // The values of quantities with more than one element are the values of the value matrix backend.
  const AngularVelocityInA angularVelocity{pi / 2.0, -pi, 2.0 * pi};
  static_assert(std::is_same_v<decltype(toUnit(angularVelocity, scales::degreePerSecond)), ValueMatrix<double, 3, 1>>);
  EXPECT_TRUE(toUnit(angularVelocity, scales::degreePerSecond).isApprox(ValueMatrix<double, 3, 1>{90.0, -180.0, 360.0}, 1e-15));
  EXPECT_EQ(toUnit(PositionInA{1.5, -0.25, 0.0}, scales::millimetre), (ValueMatrix<double, 3, 1>{1500.0, -250.0, 0.0}));
}

TEST(TestScale, RoundTrip) {  // NOLINT
  const ValueMatrix<double, 3, 1> values{12.5, -0.75, 3.0e5};
  EXPECT_TRUE(toUnit(fromUnit<AngularVelocityInA>(values, scales::degreePerSecond), scales::degreePerSecond).isApprox(values, 1e-15));
  EXPECT_TRUE(
      toUnit(fromUnit<AngularVelocityInA>(values, scales::revolutionPerMinute), scales::revolutionPerMinute).isApprox(values, 1e-15));
  EXPECT_TRUE(toUnit(fromUnit<PositionInA>(values, scales::kilometre), scales::kilometre).isApprox(values, 1e-15));
  EXPECT_NEAR(toUnit(fromUnit<QuantityD<Angle>>(-37.5, scales::degree), scales::degree), -37.5, 1e-13);
  EXPECT_NEAR(toUnit(fromUnit<QuantityD<Angle>>(-37.5, scales::turn), scales::turn), -37.5, 1e-13);
  EXPECT_NEAR(toUnit(fromUnit<QuantityD<Velocity>>(-37.5, scales::kilometrePerHour), scales::kilometrePerHour), -37.5, 1e-13);
}

TEST(TestScale, CustomScale) {  // NOLINT
  // Other scales are declared with a unit selector and a std::ratio, e.g. an SI prefix.
  constexpr Scale<scales::LengthOf, std::micro> micrometre{};
  constexpr Scale<scales::VolumeOf, std::milli> litre{};
  EXPECT_EQ(fromUnit<QuantityD<Length>>(250.0, micrometre), QuantityD<Length>{0.00025});
  EXPECT_EQ(toUnit(QuantityD<Length>{0.00025}, micrometre), 250.0);
  EXPECT_EQ(fromUnit<QuantityD<Volume>>(1.5, litre), QuantityD<Volume>{0.0015});
}

TEST(TestScale, UnitSelectors) {  // NOLINT
  // The unit selectors select the units of the units backend by their names in UnitSystem.
  using Units = AccessUnits<AccessImplementation<double>>;
  static_assert(std::is_same_v<scales::DimensionlessOf<Units>, Dimensionless>);
  static_assert(std::is_same_v<scales::AngleOf<Units>, Angle>);
  static_assert(std::is_same_v<scales::LengthOf<Units>, Length>);
  static_assert(std::is_same_v<scales::MassOf<Units>, Mass>);
  static_assert(std::is_same_v<scales::TimeOf<Units>, Time>);
  static_assert(std::is_same_v<scales::AreaOf<Units>, Area>);
  static_assert(std::is_same_v<scales::VolumeOf<Units>, Volume>);
  static_assert(std::is_same_v<scales::VelocityOf<Units>, Velocity>);
  static_assert(std::is_same_v<scales::AccelerationOf<Units>, Acceleration>);
  static_assert(std::is_same_v<scales::FrequencyOf<Units>, Frequency>);
  static_assert(std::is_same_v<scales::AngularVelocityOf<Units>, AngularVelocity>);
  static_assert(std::is_same_v<scales::AngularAccelerationOf<Units>, AngularAcceleration>);
  static_assert(std::is_same_v<scales::ForceOf<Units>, Force>);
  static_assert(std::is_same_v<scales::EnergyOf<Units>, Energy>);
  static_assert(std::is_same_v<scales::TorqueOf<Units>, Torque>);
}

TEST(TestScale, ConvertsSiPrefixesCorrectlyRounded) {  // NOLINT
  // A conversion with an SI prefix divides by its power of 10, or multiplies by it, which rounds once. Multiplying by 0.001,
  // which is rounded itself, would give 0.0018571428571428573 here.
  const double value = 13.0 / 7.0;
  EXPECT_EQ(fromUnit<QuantityD<Length>>(value, scales::millimetre).getValue(), value / 1000.0);
  EXPECT_EQ(toUnit(QuantityD<Length>{value}, scales::kilometre), value / 1000.0);
}

#if UNITS_IMPLEMENTATION == UNITS_IMPLEMENTATION_MP_UNITS
TEST(TestScale, FromQuantityOfMpUnits) {  // NOLINT
  namespace si = mp_units::si;
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Angle>>(90.0 * si::degree).isApprox(QuantityD<Angle>{pi / 2.0}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<AngularVelocity>>(90.0 * si::degree / si::second)
                  .isApprox(QuantityD<AngularVelocity>{pi / 2.0}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Length>>(1500.0 * si::milli<si::metre>).isApprox(QuantityD<Length>{1.5}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Mass>>(500.0 * si::gram).isApprox(QuantityD<Mass>{0.5}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Force>>(2.0 * si::kilo<si::newton>).isApprox(QuantityD<Force>{2000.0}, 1e-15));
  EXPECT_TRUE(
      wuzp_mp_units::fromQuantity<QuantityD<Velocity>>(36.0 * si::kilo<si::metre> / si::hour).isApprox(QuantityD<Velocity>{10.0}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<TimePointInA>(2.0 * si::minute).isApprox(TimePointInA{120.0}, 1e-15));
}

TEST(TestScale, FromQuantityOfMpUnitsConvertsInValueType) {  // NOLINT
  // A quantity of float values converts into double values in double precision: in float, these values would be off by a
  // relative 3e-8.
  namespace si = mp_units::si;
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Angle>>(90.0F * si::degree).isApprox(QuantityD<Angle>{pi / 2.0}, 1e-15));
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<Length>>(150.0F * si::milli<si::metre>).isApprox(QuantityD<Length>{0.15}, 1e-15));
}

TEST(TestScale, ToQuantityOfMpUnits) {  // NOLINT
  namespace si = mp_units::si;
  const mp_units::quantity<si::degree, double> angle = wuzp_mp_units::toQuantity(QuantityD<Angle>{pi / 2.0}, si::degree);
  EXPECT_NEAR(angle.numerical_value_in(si::degree), 90.0, 1e-13);
  const mp_units::quantity<si::milli<si::metre>, double> length = wuzp_mp_units::toQuantity(QuantityD<Length>{1.5}, si::milli<si::metre>);
  EXPECT_NEAR(length.numerical_value_in(si::milli<si::metre>), 1500.0, 1e-12);
  const auto force = wuzp_mp_units::toQuantity(QuantityD<Force>{2000.0}, si::kilo<si::newton>);
  EXPECT_NEAR(force.numerical_value_in(si::kilo<si::newton>), 2.0, 1e-15);
  // A point is converted by its components, the difference from the origin of its coordinate system.
  const auto sinceEpoch = wuzp_mp_units::toQuantity(TimePointInA{120.0}.getQuantity(), si::minute);
  EXPECT_NEAR(sinceEpoch.numerical_value_in(si::minute), 2.0, 1e-15);
  // The conversions of mp-units are each other's inverse.
  EXPECT_TRUE(wuzp_mp_units::fromQuantity<QuantityD<AngularVelocity>>(
                  wuzp_mp_units::toQuantity(QuantityD<AngularVelocity>{-0.75}, si::degree / si::second))
                  .isApprox(QuantityD<AngularVelocity>{-0.75}, 1e-15));
}
#elif UNITS_IMPLEMENTATION == UNITS_IMPLEMENTATION_BOOST
TEST(TestScale, FromQuantityOfBoostUnits) {  // NOLINT
  namespace units = boost::units;
  using Minute = units::metric::minute_base_unit::unit_type;
  // Boost.Units converts degrees with 2 pi rounded to 6.28318530718 (boost/units/base_units/angle/degree.hpp), which is accurate
  // to a relative 1e-13.
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<Angle>>(90.0 * units::degree::degrees).isApprox(QuantityD<Angle>{pi / 2.0}, 1e-12));
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<AngularVelocity>>(90.0 * units::degree::degrees / units::si::seconds)
                  .isApprox(QuantityD<AngularVelocity>{pi / 2.0}, 1e-12));
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<Length>>(150.0 * units::cgs::centimeters).isApprox(QuantityD<Length>{1.5}, 1e-15));
  EXPECT_TRUE(
      wuzp_boost::fromQuantity<QuantityD<Length>>(1.5 * units::si::kilo * units::si::meters).isApprox(QuantityD<Length>{1500.0}, 1e-15));
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<Mass>>(500.0 * units::cgs::grams).isApprox(QuantityD<Mass>{0.5}, 1e-15));
  // A quantity in a coherent SI unit keeps its value.
  EXPECT_EQ(wuzp_boost::fromQuantity<QuantityD<Force>>(2.0 * units::si::newtons), QuantityD<Force>{2.0});
  EXPECT_TRUE(wuzp_boost::fromQuantity<TimePointInA>(2.0 * Minute{}).isApprox(TimePointInA{120.0}, 1e-15));
}

TEST(TestScale, FromQuantityOfBoostUnitsConvertsInValueType) {  // NOLINT
  // A quantity of float values converts into double values in double precision: in float, this value would be off by a relative
  // 4e-8.
  namespace units = boost::units;
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<Length>>(15.0F * units::cgs::centimeters).isApprox(QuantityD<Length>{0.15}, 1e-15));
}

TEST(TestScale, ToQuantityOfBoostUnits) {  // NOLINT
  namespace units = boost::units;
  // Boost.Units converts degrees with 2 pi rounded to 6.28318530718, see above.
  const units::quantity<units::degree::plane_angle> angle = wuzp_boost::toQuantity(QuantityD<Angle>{pi / 2.0}, units::degree::degrees);
  EXPECT_NEAR(angle.value(), 90.0, 1e-10);
  const units::quantity<units::cgs::length> length = wuzp_boost::toQuantity(QuantityD<Length>{1.5}, units::cgs::centimeters);
  EXPECT_NEAR(length.value(), 150.0, 1e-12);
  // A point is converted by its components, the difference from the origin of its coordinate system.
  const auto sinceEpoch = wuzp_boost::toQuantity(TimePointInA{120.0}.getQuantity(), units::metric::minute_base_unit::unit_type{});
  EXPECT_NEAR(sinceEpoch.value(), 2.0, 1e-15);
  // The conversions of Boost.Units are each other's inverse.
  EXPECT_TRUE(wuzp_boost::fromQuantity<QuantityD<AngularVelocity>>(
                  wuzp_boost::toQuantity(QuantityD<AngularVelocity>{-0.75}, units::degree::degrees / units::si::seconds))
                  .isApprox(QuantityD<AngularVelocity>{-0.75}, 1e-15));
}
#endif
