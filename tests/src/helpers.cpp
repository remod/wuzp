#include <vector>

#include <gtest/gtest.h>

#include "wuzp/core/helpers.hpp"

using namespace wuzp;  // NOLINT

template <typename T>
struct MyTemplate {};
template <typename T>
using MyTemplateAlias = MyTemplate<T>;
template <typename T0, typename T1>
struct MyOtherTemplate {};
template <typename T0, typename T1>
using MyOtherTemplateAlias = MyOtherTemplate<T1, T0>;

TEST(TestHelpers, IsSpecialization) {  // NOLINT
  static_assert(wuzp::internal::IsSpecialization<MyTemplate<int>, MyTemplate>::value);
  static_assert(!wuzp::internal::IsSpecialization<double, MyTemplate>::value);

  static_assert(wuzp::internal::IsSpecialization<MyTemplateAlias<int>, MyTemplateAlias>::value);
  static_assert(wuzp::internal::IsSpecialization<MyTemplate<int>, MyTemplateAlias>::value);
  static_assert(wuzp::internal::IsSpecialization<MyTemplateAlias<int>, MyTemplate>::value);

  static_assert(!wuzp::internal::IsSpecialization<MyTemplate<int>, MyOtherTemplate>::value);

  // An alias template that changes the arguments is not recognized: the arguments of an alias cannot be deduced. E.g. a Quantity
  // is a Quantities, which IsQuantity in Quantities.hpp recognizes instead.
  static_assert(!wuzp::internal::IsSpecialization<MyOtherTemplateAlias<int, double>, MyOtherTemplateAlias>::value);
}

TEST(TestHelpers, AreSame) {  // NOLINT
  static_assert(wuzp::internal::areSame<double>);
  static_assert(wuzp::internal::areSame<double, double>);
  static_assert(wuzp::internal::areSame<double, double, double>);
  static_assert(!wuzp::internal::areSame<double, double, int>);
}

// Records the values that its comma operator is applied to.
class CommaRecorder {
 public:
  explicit CommaRecorder(std::vector<int>& values) : values_(&values) {}
  CommaRecorder operator,(int value) const {
    values_->push_back(value);
    return *this;
  }

 private:
  std::vector<int>* values_;
};

TEST(TestHelpers, ApplyCommas) {  // NOLINT
  std::vector<int> values;
  applyCommas(CommaRecorder{values}, 1, 2, 3);
  EXPECT_EQ(values, (std::vector<int>{1, 2, 3}));
}
