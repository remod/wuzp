#include <cmath>
#include <stdexcept>
#include <type_traits>

#include <gtest/gtest.h>

#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/TypeMatrix.hpp"

#include "Unit.hpp"
#include "ValueMatrix.hpp"
#include "to_string.hpp"

using namespace wuzp;  // NOLINT

template <int Rows, int Cols>
using TestValues = ValueMatrix<double, Rows, Cols>;
template <int Rows, int Cols>
using TestUnitMatrix = TypeMatrix<Rows, Cols, Length>;
template <int Rows, int Cols>
using TestQuantities = Quantities<TestValues<Rows, Cols>, TestUnitMatrix<Rows, Cols>>;

using LengthQuantityI = QuantityI<Length>;
using SquaredLengthQuantityI = QuantityI<Power<Length, Integer<2>>::type>;
using AreaQuantityI = QuantityI<Area>;

TEST(TestQuantities2, Dimension) {  // NOLINT
  static_assert(Dimension<TestQuantities<1, 1>>::value == 0);
  static_assert(Dimension<TestQuantities<3, 1>>::value == 1);
  static_assert(Dimension<TestQuantities<1, 2>>::value == 1);
  static_assert(Dimension<TestQuantities<3, 2>>::value == 2);
}

TEST(TestQuantities2, Rows) {  // NOLINT
  static_assert(Rows<TestQuantities<3, 2>>::value == 3);
}

TEST(TestQuantities2, Cols) {  // NOLINT
  static_assert(Cols<TestQuantities<3, 2>>::value == 2);
}

TEST(TestQuantities2, GetTag) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 4, 1>;
  using MyValue = ValueMatrix<int, 1, 1>;
  using MyUnitMatrix = TypeMatrix<4, 1, Length, Area, Volume, Mass>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, MyQuantityMatrix>::type, wuzp::internal::FromSimilar>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, const MyQuantityMatrix&>::type, wuzp::internal::FromSimilar>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, MyQuantityMatrix&&>::type, wuzp::internal::FromSimilar>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, Quantity<MyValue, Length>>::type, wuzp::internal::FromSimilar>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, Quantity<MyValue, Length>, Quantity<MyValue, Area>,
                                                      Quantity<MyValue, Volume>, Quantity<MyValue, Mass>>::type,
                               wuzp::internal::FromImplementation>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, MyValueMatrix>::type, wuzp::internal::FromImplementationArgs>);
  static_assert(std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, double>::type, wuzp::internal::FromImplementationArgs>);
  static_assert(
      std::is_same_v<wuzp::internal::GetTag<MyQuantityMatrix, double, int, float, double>::type, wuzp::internal::FromImplementationArgs>);
}

TEST(TestQuantities2, EmptyConstructor) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  [[maybe_unused]] const MyQuantityMatrix myMatrix;
}

TEST(TestQuantities2, ConstructImplicitlyFromQuantities) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyQuantityMatrix quantities1{1, 2, 3, 4, 5, 6};
  const MyQuantityMatrix quantities2{6, 5, 4, 3, 2, 1};
  // Use = instead of {} to trigger implicit conversion.
  const MyQuantityMatrix quantities3 = quantities1 + quantities2;
  const MyQuantityMatrix quantities = quantities3;
  EXPECT_EQ(quantities, quantities3);
  EXPECT_EQ(quantities, (MyQuantityMatrix{7, 7, 7, 7, 7, 7}));
}

TEST(TestQuantities2, ConstructExplicitlyFromQuantities) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyQuantity = LengthQuantityI;
  const MyQuantityMatrix quantities{MyQuantity{1}, MyQuantity{2}, MyQuantity{3}, MyQuantity{4}, MyQuantity{5}, MyQuantity{6}};
  const MyValueMatrix values{1, 2, 3, 4, 5, 6};
  EXPECT_EQ(quantities.getValues(), values);
}

TEST(TestQuantities2, ConstructExplicitlyFromValues) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyValueMatrix values{1, 2, 3, 4, 5, 6};
  const MyQuantityMatrix quantities{values};
  EXPECT_EQ(quantities.getValues(), values);
}

TEST(TestQuantities2, ConstructExplicitlyFromCsv) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyValueMatrix values{1, 2, 3, 4, 5, 6};
  const MyQuantityMatrix quantities{1, 2, 3, 4, 5, 6};
  EXPECT_EQ(quantities.getValues(), values);
}

TEST(TestQuantities2, ConstructExplicitlyFromConstValues) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyValueMatrix values{1, 2, 3, 4, 5, 6};
  const int v1{1};
  const int v2{2};
  const int v3{3};
  const int v4{4};
  const int v5{5};
  const int v6{6};
  const MyQuantityMatrix quantities{v1, v2, v3, v4, v5, v6};
  EXPECT_EQ(quantities.getValues(), values);
}

TEST(TestQuantities2, ConstructFromGoodQuantities) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 4, 1>;
  using MyUnitMatrix = TypeMatrix<4, 1, Length, Area, Volume, Mass>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyQuantityMatrix quantities{Quantity<ValueI, Length>{1}, Quantity<ValueI, Area>{2}, Quantity<ValueI, Volume>{3},
                                    Quantity<ValueI, Mass>{4}};
}

class TestQuantitiesFixture : public ::testing::Test {
 public:
  using MyValueMatrix = ValueMatrixI<2, 3>;
  using MyUnitMatrix = TypeMatrix<2, 3, Length, Area, Volume, Mass, Force, Energy>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;

  const MyValueMatrix& getValues1() const { return values1_; }
  const MyValueMatrix& getValues2() const { return values2_; }
  const MyQuantityMatrix& getQuantities1() const { return quantities1_; }
  const MyQuantityMatrix& getQuantities2() const { return quantities2_; }
  MyQuantityMatrix& getQuantities1() { return quantities1_; }

 protected:
  void SetUp() override {
    quantities1_.setValues(values1_);
    quantities2_.setValues(values2_);
  }

 private:
  MyValueMatrix values1_{1, 2, 3, 4, 5, 6};
  MyQuantityMatrix quantities1_;
  MyValueMatrix values2_{3, 1, 4, 1, 5, 9};
  MyQuantityMatrix quantities2_;
};

TEST_F(TestQuantitiesFixture, SetGetValues) {  // NOLINT
  EXPECT_EQ(getValues1(), getValues1());

  EXPECT_EQ(getQuantities1().getValues(), getValues1());
  getQuantities1().setValues(getValues2());
  EXPECT_EQ(getQuantities1().getValues(), getValues2());
}

TEST_F(TestQuantitiesFixture, StreamOperator) {  // NOLINT
  // Quantities print their values, like the backend prints them.
  EXPECT_EQ(toString(getQuantities1()), toString(getValues1()));
}

TEST_F(TestQuantitiesFixture, SetGetQuantity) {  // NOLINT
  using EnergyQuantity = QuantityI<Energy>;
  EXPECT_EQ((getQuantities1().get<1, 2>()), (EnergyQuantity{getValues1().get<1, 2>()}));
  const EnergyQuantity quantity{7};
  getQuantities1().set<1, 2>(quantity);
  EXPECT_EQ((getQuantities1().get<1, 2>()), quantity);
}

// A quantity of another value type is set like an element of the values (see ValuesWrapper::set()), e.g. an int quantity for
// double quantities. Compile test ValuesWrapper.SetWiderElement checks that the others are rejected.
TEST(TestQuantities2, SetQuantityOfAnotherValueType) {  // NOLINT
  auto quantities = TestQuantities<2, 1>::zero();
  quantities.set<0, 0>(LengthQuantityI{2});
  quantities.set(1, 0, LengthQuantityI{3});
  EXPECT_EQ(quantities, (TestQuantities<2, 1>{2.0, 3.0}));
}

// Quantities of dimension 1, a column or a row, have a single index, like v(i) in Eigen (#75): the row of a column and the column
// of a row, and the only element of a 1x1 matrix has the index 0. The compile-time index selects the unit of the element, the
// run-time index requires a single unit.
TEST(TestQuantities2, SetGetQuantityBySingleIndex) {  // NOLINT
  using Column = Quantities<ValueMatrix<int, 3, 1>, TypeMatrix<3, 1, Length, Mass, Time>>;
  using Row = Quantities<ValueMatrix<int, 1, 3>, TypeMatrix<1, 3, Length, Mass, Time>>;
  Column column{1, 2, 3};
  EXPECT_EQ(column.get<1>(), QuantityI<Mass>{2});
  column.set<2>(QuantityI<Time>{4});
  EXPECT_EQ(column, (Column{1, 2, 4}));
  Row row{1, 2, 3};
  EXPECT_EQ(row.get<1>(), QuantityI<Mass>{2});
  row.set<2>(QuantityI<Time>{4});
  EXPECT_EQ(row, (Row{1, 2, 4}));

  auto homogeneousColumn = TestQuantities<3, 1>::zero();
  homogeneousColumn.set(1, LengthQuantityI{2});
  EXPECT_EQ(homogeneousColumn.get(1), QuantityD<Length>{2.0});
  EXPECT_EQ(homogeneousColumn, (TestQuantities<3, 1>{0.0, 2.0, 0.0}));
  auto homogeneousRow = TestQuantities<1, 3>::zero();
  homogeneousRow.set(2, LengthQuantityI{3});
  EXPECT_EQ(homogeneousRow.get(2), QuantityD<Length>{3.0});
  EXPECT_EQ(homogeneousRow, (TestQuantities<1, 3>{0.0, 0.0, 3.0}));
  QuantityI<Mass> mass{1};
  EXPECT_EQ(mass.get<0>(), mass);
  mass.set(0, QuantityI<Mass>{2});
  EXPECT_EQ(mass.get(0), QuantityI<Mass>{2});
}

TEST_F(TestQuantitiesFixture, Sum) {  // NOLINT
  EXPECT_EQ(getQuantities1() + getQuantities2(), (MyQuantityMatrix{4, 3, 7, 5, 10, 15}));
}

TEST_F(TestQuantitiesFixture, Difference) {  // NOLINT
  EXPECT_EQ(getQuantities1() - getQuantities2(), (MyQuantityMatrix{-2, 1, -1, 3, 0, -3}));
}

TEST_F(TestQuantitiesFixture, EqualityOperator) {  // NOLINT
  EXPECT_EQ(getQuantities1(), getQuantities1());
}

TEST_F(TestQuantitiesFixture, InequalityOperator) {  // NOLINT
  EXPECT_NE(getQuantities1(), getQuantities1() + getQuantities2());
}

TEST_F(TestQuantitiesFixture, Block) {  // NOLINT
  using MyValueMatrixB = ValueMatrix<int, 2, 2>;
  using MyUnitMatrixB = TypeMatrix<2, 2, Area, Volume, Force, Energy>;
  using MyQuantityMatrixB = Quantities<MyValueMatrixB, MyUnitMatrixB>;
  const MyValueMatrixB valuesB{2, 3, 5, 6};
  const MyQuantityMatrixB quantitiesB{valuesB};
  EXPECT_EQ((getQuantities1().block<0, 1, 2, 2>()), quantitiesB);
}

TEST_F(TestQuantitiesFixture, Transpose) {  // NOLINT
  using MyValueMatrixT = ValueMatrix<int, 3, 2>;
  using MyUnitMatrixT = TypeMatrix<3, 2, Length, Mass, Area, Force, Volume, Energy>;
  using MyQuantityMatrixT = Quantities<MyValueMatrixT, MyUnitMatrixT>;
  const MyValueMatrixT valuesT{1, 4, 2, 5, 3, 6};
  const MyQuantityMatrixT quantitiesT{valuesT};
  EXPECT_EQ(getQuantities1().transpose(), quantitiesT);
}

TEST(TestQuantities2, ProductWithBuiltinValue) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyValue = int;
  const MyValue value{2};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrix result{2, 4, 6, 8};
  EXPECT_EQ(product(quantities, value), result);
  EXPECT_EQ(product(value, quantities), result);
  EXPECT_EQ(quantities * value, result);
  EXPECT_EQ(value * quantities, result);
}

TEST(TestQuantities2, ProductWithBuiltinValueChained) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 1, 1>;
  using MyUnitMatrix = TypeMatrix<1, 1, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyUnitMatrixResult = TypeMatrix<1, 1, Area>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  using MyValue = int;
  const MyValue value{2};
  const MyValueMatrix values{1};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrixResult result{2};
  EXPECT_EQ(value * (quantities * quantities), result);
}

TEST(TestQuantities2, ProductWithValue) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const ValueI value{2};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrix result{2, 4, 6, 8};
  EXPECT_EQ(product(quantities, value), result);
  EXPECT_EQ(product(value, quantities), result);
  EXPECT_EQ(quantities * value, result);
  EXPECT_EQ(value * quantities, result);
}

TEST(TestQuantities2, ProductWithValues) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrix result{1, 4, 9, 16};
  EXPECT_EQ(product(quantities, values), result);
  EXPECT_EQ(product(values, quantities), result);
  EXPECT_EQ(quantities * values, result);
  EXPECT_EQ(values * quantities, result);
}

TEST(TestQuantities2, ProductWithQuantity) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyQuantity = QuantityI<Length>;
  using MyUnitMatrixResult = TypeMatrix<2, 2, Area>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const int value{2};
  const MyQuantity quantity{value};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrixResult result{2, 4, 6, 8};
  EXPECT_EQ(product(quantities, quantity), result);
  EXPECT_EQ(product(quantity, quantities), result);
  EXPECT_EQ(quantities * quantity, result);
  EXPECT_EQ(quantity * quantities, result);
}

TEST(TestQuantities2, ProductWithQuantities) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyUnitMatrixResult = TypeMatrix<2, 2, Area>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  const MyQuantityMatrixResult result{1, 4, 9, 16};
  EXPECT_EQ(product(quantities, quantities), result);
  EXPECT_EQ(quantities * quantities, result);
}

TEST(TestQuantities2, DotProduct) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 4, 1>;
  using MyUnitMatrix = TypeMatrix<4, 1, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyQuantityMatrix lhs{1, 2, 3, 4};
  const MyQuantityMatrix rhs{0, 3, -1, 2};
  const AreaQuantityI result{11};
  EXPECT_EQ(lhs.dotProduct(rhs), result);
}

TEST(TestQuantities2, DotProduct1x1Matrices) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 1, 1>;
  using MyUnitMatrix = TypeMatrix<1, 1, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyQuantityMatrix lhs{1};
  const MyQuantityMatrix rhs{2};
  const AreaQuantityI result{2};
  EXPECT_EQ(lhs.dotProduct(rhs), result);
}

TEST(TestQuantities2, CrossProduct) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 3, 1>;
  using MyUnitMatrix = TypeMatrix<3, 1, Length>;
  using MyUnitMatrixResult = TypeMatrix<3, 1, Area>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const MyQuantityMatrix lhs{1, 2, 3};
  const MyQuantityMatrix rhs{-1, 3, 4};
  const MyQuantityMatrixResult result{-1, -7, 5};
  EXPECT_EQ(lhs.crossProduct(rhs), result);
}

TEST(TestQuantities2, DivisionWithBuiltinValue) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyValue = int;
  const MyValue value{2};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  EXPECT_EQ(division(quantities, value), MyQuantityMatrix{values / value});
  EXPECT_EQ(quantities / value, MyQuantityMatrix{values / value});
}

TEST(TestQuantities2, DivisionWithValue) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const ValueI value{2};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  EXPECT_EQ(division(quantities, value), MyQuantityMatrix{values / value});
  EXPECT_EQ(quantities / value, MyQuantityMatrix{values / value});
}

TEST(TestQuantities2, DivisionWithQuantity) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyValue = int;
  using MyUnitMatrixResult = TypeMatrix<2, 2, Dimensionless>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const MyValue value{2};
  const LengthQuantityI quantity{value};
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix quantities{values};
  EXPECT_EQ(division(quantities, quantity), (MyQuantityMatrixResult{0, 1, 1, 2}));
  EXPECT_EQ(quantities / quantity, (MyQuantityMatrixResult{0, 1, 1, 2}));
}

// The elementwise quotient of quantities of the same size, e.g. for cwiseQuotient() of tensors.
TEST(TestQuantities2, DivisionWithQuantities) {  // NOLINT
  using Lhs = Quantities<ValueMatrix<int, 2, 2>, TypeMatrix<2, 2, Length, Area, Length, Area>>;
  using Rhs = Quantities<ValueMatrix<int, 2, 2>, TypeMatrix<2, 2, Time, Length, Length, Time>>;
  using Result = Quantities<ValueMatrix<int, 2, 2>, TypeMatrix<2, 2, Velocity, Length, Dimensionless, Division<Area, Time>::type>>;
  EXPECT_EQ(division(Lhs{6, 8, 9, 4}, Rhs{3, 2, 3, 4}), (Result{2, 4, 3, 1}));
}

TEST(TestQuantities2, Chain) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix1 = TypeMatrix<2, 2, Length>;
  using MyUnitMatrix2 = TypeMatrix<2, 2, Area>;
  using MyUnitMatrixResult = TypeMatrix<2, 2, Area>;
  using MyQuantityMatrix1 = Quantities<MyValueMatrix, MyUnitMatrix1>;
  using MyQuantityMatrix2 = Quantities<MyValueMatrix, MyUnitMatrix2>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const MyValueMatrix values{1, 2, 3, 4};
  const MyQuantityMatrix1 quantities1{values};
  const MyQuantityMatrix2 quantities2{values};
  EXPECT_EQ(quantities2 + quantities1 * quantities1, (MyQuantityMatrixResult{2, 6, 12, 20}));
}

TEST(TestQuantities, CwiseInverse) {  // NOLINT
  using MyValueMatrix = ValueMatrix<double, 3, 2>;
  using MyUnitMatrix = TypeMatrix<3, 2, Time>;
  using MyUnitMatrixResult = TypeMatrix<3, 2, Frequency>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using MyQuantityMatrixResult = Quantities<MyValueMatrix, MyUnitMatrixResult>;
  const MyQuantityMatrix quantities{1.0, 2.0, 4.0, 0.5, 10.0, 0.2};
  const MyQuantityMatrixResult result{1.0, 0.5, 0.25, 2.0, 0.1, 5.0};
  EXPECT_TRUE(quantities.cwiseInverse().isApprox(result));
  // The units are inverted elementwise, not transposed like those of the matrix inverse.
  using MixedQuantities = Quantities<ValueMatrix<double, 2, 2>, TypeMatrix<2, 2, Length, Mass, Time, Area>>;
  using MixedReciprocals =
      Quantities<ValueMatrix<double, 2, 2>,
                 TypeMatrix<2, 2, Inverse<Length>::type, Inverse<Mass>::type, Inverse<Time>::type, Inverse<Area>::type>>;
  EXPECT_TRUE((MixedQuantities{1.0, 2.0, 4.0, 0.5}.cwiseInverse().isApprox(MixedReciprocals{1.0, 0.5, 0.25, 2.0})));
}

class TestQuantitiesInvertible : public ::testing::Test {
 public:
  using MyValueMatrix = ValueMatrix<double, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Time>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;

  const MyValueMatrix& getValues() const { return values_; }
  const MyQuantityMatrix& getQuantities() const { return quantities_; }

 protected:
  void SetUp() override { quantities_.setValues(values_); }

 private:
  MyValueMatrix values_{4.0, 7.0, 2.0, 6.0};
  MyQuantityMatrix quantities_;
};

TEST_F(TestQuantitiesInvertible, Inverse) {  // NOLINT
  using MyUnitMatrixInv = TypeMatrix<2, 2, Frequency>;
  using MyQuantityMatrixInv = Quantities<MyValueMatrix, MyUnitMatrixInv>;
  const MyValueMatrix valuesInv{0.6, -0.7, -0.2, 0.4};
  const MyQuantityMatrixInv quantitiesInv{valuesInv};
  EXPECT_TRUE(getQuantities().inverse().isApprox(quantitiesInv));
}

TEST(TestQuantities, Norm) {  // NOLINT
  using MyValueVector = ValueVector<int, 3>;
  using MyUnitVector = TypeVector<3, Length>;
  using MyQuantityMatrix = Quantities<MyValueVector, MyUnitVector>;
  const MyQuantityMatrix quantities{3, 0, 4};
  EXPECT_EQ(quantities.norm(), LengthQuantityI{5});
}

TEST(TestQuantities, SquaredNorm) {  // NOLINT
  using MyValueVector = ValueVector<int, 3>;
  using MyUnitVector = TypeVector<3, Length>;
  using MyQuantityMatrix = Quantities<MyValueVector, MyUnitVector>;
  const MyQuantityMatrix quantities{3, 0, 4};
  EXPECT_EQ(quantities.squaredNorm(), SquaredLengthQuantityI{25});
}

TEST(TestQuantities, Determinant) {  // NOLINT
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Length>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  const MyQuantityMatrix quantities{-1, 2, 3, 1};
  EXPECT_EQ(quantities.determinant(), AreaQuantityI{-7});
}

TEST(TestQuantities, DeterminantOfMassMatrix) {  // NOLINT
  // A mass matrix with a translational and a rotational degree of freedom: [[kg, kg m], [kg m, kg m^2]]. Its units describe
  // a linear map (from accelerations to forces and torques), so its determinant has a well-defined unit: kg^2 m^2.
  using MassLength = Product<Mass, Length>::type;
  using MassArea = Product<Mass, Area>::type;
  using MyValueMatrix = ValueMatrix<int, 2, 2>;
  using MyUnitMatrix = TypeMatrix<2, 2, Mass, MassLength, MassLength, MassArea>;
  using MyQuantityMatrix = Quantities<MyValueMatrix, MyUnitMatrix>;
  using DeterminantQuantity = QuantityI<Product<Power<Mass, Integer<2>>::type, Area>::type>;
  const MyQuantityMatrix quantities{2, 3, 3, 5};
  EXPECT_EQ(quantities.determinant(), DeterminantQuantity{1});
}

// The inverse of a mass matrix maps forces and torques back to accelerations: its units are the transposed reciprocals,
// [[1/kg, 1/(kg m)], [1/(kg m), 1/(kg m^2)]] (Hart, Multidimensional Analysis, 1995).
TEST(TestQuantities, InverseOfMassMatrix) {  // NOLINT
  using MassLength = Product<Mass, Length>::type;
  using MassArea = Product<Mass, Area>::type;
  using MyQuantityMatrix = Quantities<ValueMatrix<double, 2, 2>, TypeMatrix<2, 2, Mass, MassLength, MassLength, MassArea>>;
  using MyInverseMatrix =
      Quantities<ValueMatrix<double, 2, 2>,
                 TypeMatrix<2, 2, Inverse<Mass>::type, Inverse<MassLength>::type, Inverse<MassLength>::type, Inverse<MassArea>::type>>;
  const MyQuantityMatrix quantities{2.0, 3.0, 3.0, 5.0};
  EXPECT_TRUE(quantities.inverse().isApprox(MyInverseMatrix{5.0, -3.0, -3.0, 2.0}, 1e-12));
}

// The determinant of a 1x1 matrix is its element.
TEST(TestQuantities, DeterminantOfScalar) {  // NOLINT
  EXPECT_EQ((Quantities<ValueMatrix<int, 1, 1>, TypeMatrix<1, 1, Length>>{3}.determinant()), LengthQuantityI{3});
}

// The functions of one argument apply elementwise, also to heterogeneous units: e.g. pow<2>() raises every element and its unit to
// the power, like the elementwise product of quantities.
TEST(TestQuantities, ElementwisePower) {  // NOLINT
  using MyQuantities = Quantities<ValueMatrix<double, 2, 2>, TypeMatrix<2, 2, Length, Time, Area, Dimensionless>>;
  using MySquares = Quantities<ValueMatrix<double, 2, 2>,
                               TypeMatrix<2, 2, Area, Power<Time, Integer<2>>::type, Power<Area, Integer<2>>::type, Dimensionless>>;
  static_assert(std::is_same_v<Power<MyQuantities, Integer<2>>::type, MySquares>);
  const MyQuantities quantities{1.0, -2.0, 3.0, 0.5};
  const MySquares squares = pow<2>(quantities);
  EXPECT_EQ(squares, (MySquares{1.0, 4.0, 9.0, 0.25}));
  EXPECT_EQ(squares, quantities * quantities);
  // The rational powers and their real roots of negative values are those of a single quantity (see TestQuantity).
  using MyVolumes = Quantities<ValueMatrix<double, 3, 1>, TypeVector<3, Volume>>;
  const MyVolumes volumes{8.0, -27.0, 64.0};
  const Quantities<ValueMatrix<double, 3, 1>, TypeVector<3, Length>> edges = pow<1, 3>(volumes);
  EXPECT_TRUE(edges.isApprox(Quantities<ValueMatrix<double, 3, 1>, TypeVector<3, Length>>{2.0, -3.0, 4.0}, 1e-12));
  EXPECT_EQ(cbrt(volumes), edges);
  EXPECT_EQ((pow<Rational<1, 3>>(volumes)), edges);
}

TEST(TestQuantities, ElementwiseRoots) {  // NOLINT
  using MyAreas = Quantities<ValueMatrix<double, 1, 3>, TypeMatrix<1, 3, Area>>;
  using MyLengths = Quantities<ValueMatrix<double, 1, 3>, TypeMatrix<1, 3, Length>>;
  const MyLengths lengths = sqrt(MyAreas{4.0, 9.0, 2.0});
  EXPECT_EQ(lengths, (MyLengths{2.0, 3.0, std::sqrt(2.0)}));
  // Heterogeneous units, an area and a squared time. Units whose roots have rational exponents, e.g. the square root of a volume,
  // are not required of a units backend: the archetype has integer exponents only.
  using MixedQuantities = Quantities<ValueMatrix<double, 2, 1>, TypeVector<2, Area, Power<Time, Integer<2>>::type>>;
  using MixedRoots = Quantities<ValueMatrix<double, 2, 1>, TypeVector<2, Length, Time>>;
  EXPECT_TRUE(sqrt(MixedQuantities{4.0, 8.0}).isApprox(MixedRoots{2.0, std::sqrt(8.0)}, 1e-12));
  // Integer values are truncated, and integer values without a real root throw, from the function the backend applies.
  using MyAreasI = Quantities<ValueMatrix<int, 2, 1>, TypeVector<2, Area>>;
  using MyLengthsI = Quantities<ValueMatrix<int, 2, 1>, TypeVector<2, Length>>;
  EXPECT_EQ(sqrt(MyAreasI{16, 5}), (MyLengthsI{4, 2}));
  EXPECT_THROW(sqrt(MyAreasI{4, -4}), std::domain_error);
}

TEST(TestQuantities, ElementwiseAbsoluteValue) {  // NOLINT
  using MyQuantities = Quantities<ValueMatrix<int, 2, 2>, TypeMatrix<2, 2, Length, Time, Mass, Area>>;
  EXPECT_EQ(abs(MyQuantities{-1, 2, -3, 0}), (MyQuantities{1, 2, 3, 0}));
}

// The functions of dimensionless quantities apply elementwise too: e.g. exp() of a matrix is not its matrix exponential.
TEST(TestQuantities, ElementwiseFunctionsOfDimensionlessQuantities) {  // NOLINT
  using MyAngles = Quantities<ValueMatrix<double, 2, 1>, TypeVector<2, Angle>>;
  using MyRatios = Quantities<ValueMatrix<double, 2, 1>, TypeVector<2, Dimensionless>>;
  const MyAngles angles{0.25, -0.5};
  const MyRatios sines = sin(angles);
  EXPECT_TRUE(sines.isApprox(MyRatios{std::sin(0.25), std::sin(-0.5)}, 1e-12));
  EXPECT_TRUE(cos(angles).isApprox(MyRatios{std::cos(0.25), std::cos(-0.5)}, 1e-12));
  EXPECT_TRUE(tan(angles).isApprox(MyRatios{std::tan(0.25), std::tan(-0.5)}, 1e-12));
  EXPECT_TRUE(asin(sines).isApprox(angles, 1e-12));
  EXPECT_TRUE(acos(MyRatios{1.0, 0.0}).isApprox(MyAngles{0.0, std::acos(0.0)}, 1e-12));
  EXPECT_TRUE(atan(MyRatios{1.0, -1.0}).isApprox(MyAngles{std::atan(1.0), std::atan(-1.0)}, 1e-12));
  using MyMatrix = Quantities<ValueMatrix<double, 2, 2>, TypeMatrix<2, 2, Dimensionless>>;
  const MyMatrix exponentials = exp(MyMatrix{0.0, 1.0, 1.0, 0.0});
  EXPECT_TRUE(exponentials.isApprox(MyMatrix{1.0, std::exp(1.0), std::exp(1.0), 1.0}, 1e-12));
  EXPECT_TRUE(log(exponentials).isApprox(MyMatrix{0.0, 1.0, 1.0, 0.0}, 1e-12));
}

namespace {

template <typename QuantitiesT_>
concept HasGet = requires(const QuantitiesT_& quantities) { quantities.get(); };
template <typename QuantitiesT_>
concept HasSet = requires(QuantitiesT_& quantities) { quantities.set(QuantityD<Length>{1.0}); };
template <typename QuantitiesT_>
concept HasGetBySingleIndex = requires(const QuantitiesT_& quantities) { quantities.template get<0>(); };
template <typename QuantitiesT_>
concept HasSetBySingleIndex = requires(QuantitiesT_& quantities) { quantities.template set<0>(QuantityD<Length>{1.0}); };
template <typename QuantitiesT_>
concept HasGetBySingleIndexRunTime = requires(const QuantitiesT_& quantities) { quantities.get(0); };
template <typename QuantitiesT_>
concept HasSetBySingleIndexRunTime = requires(QuantitiesT_& quantities) { quantities.set(0, QuantityD<Length>{1.0}); };
template <typename QuantitiesT_>
concept HasGetValue = requires(const QuantitiesT_& quantities) { quantities.getValue(); };
template <typename QuantitiesT_>
concept HasSetValue = requires(QuantitiesT_& quantities) { quantities.setValue(1.0); };
template <typename QuantitiesT_>
concept HasDeterminant = requires(const QuantitiesT_& quantities) { quantities.determinant(); };

}  // namespace

// The members for single quantities only exist for quantities of dimension 0, those for a single index for dimensions 0 and 1,
// and the determinant only for square matrices, including 1x1 matrices: their requires clauses remove them from the others.
TEST(TestQuantities, MembersRequireTheirDimension) {  // NOLINT
  static_assert(HasGet<TestQuantities<1, 1>>);
  static_assert(!HasGet<TestQuantities<3, 1>>);
  static_assert(HasSet<TestQuantities<1, 1>>);
  static_assert(!HasSet<TestQuantities<3, 1>>);
  static_assert(HasGetBySingleIndex<TestQuantities<3, 1>>);
  static_assert(HasGetBySingleIndex<TestQuantities<1, 3>>);
  static_assert(HasGetBySingleIndex<TestQuantities<1, 1>>);
  static_assert(!HasGetBySingleIndex<TestQuantities<3, 3>>);
  static_assert(HasSetBySingleIndex<TestQuantities<3, 1>>);
  static_assert(HasSetBySingleIndex<TestQuantities<1, 3>>);
  static_assert(HasSetBySingleIndex<TestQuantities<1, 1>>);
  static_assert(!HasSetBySingleIndex<TestQuantities<3, 3>>);
  static_assert(HasGetBySingleIndexRunTime<TestQuantities<3, 1>>);
  static_assert(HasGetBySingleIndexRunTime<TestQuantities<1, 3>>);
  static_assert(HasGetBySingleIndexRunTime<TestQuantities<1, 1>>);
  static_assert(!HasGetBySingleIndexRunTime<TestQuantities<3, 3>>);
  static_assert(HasSetBySingleIndexRunTime<TestQuantities<3, 1>>);
  static_assert(HasSetBySingleIndexRunTime<TestQuantities<1, 3>>);
  static_assert(HasSetBySingleIndexRunTime<TestQuantities<1, 1>>);
  static_assert(!HasSetBySingleIndexRunTime<TestQuantities<3, 3>>);
  static_assert(HasGetValue<TestQuantities<1, 1>>);
  static_assert(!HasGetValue<TestQuantities<3, 1>>);
  static_assert(HasSetValue<TestQuantities<1, 1>>);
  static_assert(!HasSetValue<TestQuantities<3, 1>>);
  static_assert(!HasDeterminant<TestQuantities<3, 1>>);
  static_assert(HasDeterminant<TestQuantities<1, 1>>);
  static_assert(HasDeterminant<TestQuantities<3, 3>>);
}

// The Moore-Penrose pseudo-inverse of a matrix of full rank, with the units of an inverse.
TEST(TestQuantities, PseudoInverse) {  // NOLINT
  using Wide = Quantities<TestValues<2, 3>, TypeMatrix<2, 3, Length>>;
  using WidePseudoInverse = Quantities<TestValues<3, 2>, TypeMatrix<3, 2, Inverse<Length>::type>>;
  const Wide wide{1.0, 2.0, 3.0, -1.0, 0.5, 2.0};
  const WidePseudoInverse widePseudoInverse = wide.pseudoInverse();
  // A A^+ = I for a matrix with fewer rows than columns, and A^+ is a solution of A x = b with the smallest norm.
  EXPECT_TRUE(innerProduct(wide, widePseudoInverse)
                  .isApprox(Quantities<TestValues<2, 2>, TypeMatrix<2, 2, Dimensionless>>{1.0, 0.0, 0.0, 1.0}, 1e-14));
  EXPECT_TRUE(widePseudoInverse.isApprox(innerProduct(wide.transpose(), innerProduct(wide, wide.transpose()).inverse()), 1e-15));
  // (A^T A)^-1 A^T for a matrix with more rows than columns: A^+ A = I.
  const auto tall = wide.transpose();
  EXPECT_TRUE(innerProduct(tall.pseudoInverse(), tall)
                  .isApprox(Quantities<TestValues<2, 2>, TypeMatrix<2, 2, Dimensionless>>{1.0, 0.0, 0.0, 1.0}, 1e-14));
  EXPECT_TRUE(tall.pseudoInverse().isApprox(widePseudoInverse.transpose(), 1e-14));
  // The inverse of a square matrix.
  const TestQuantities<2, 2> square{1.0, 2.0, 3.0, 4.0};
  EXPECT_EQ(square.pseudoInverse(), square.inverse());
}
