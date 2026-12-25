#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace wuzp {

namespace internal {

/**
 * False for every type, so that a `static_assert` on it fails only when the template that names it is instantiated, e.g. a
 * specialization or an overload that rejects its arguments with a message.
 * Such an overload has a deduced return type (`auto`), not `void`: every use then instantiates its body to deduce the type
 * (https://eel.is/c++draft/dcl.spec.auto.general#15), so that the `static_assert` is the first error. With `void`, a use of the
 * result, e.g. `const auto result = f(x)`, fails first, since the body may be instantiated only at the end of the translation
 * unit (https://eel.is/c++draft/temp.point#7), and MSVC then no longer reports the `static_assert` (#85).
 */
template <typename T>
struct FailOnInstantiation : public std::false_type {};

template <int Size, typename T>
using HomogeneousTuple = decltype(std::tuple_cat(std::declval<std::array<T, std::size_t{Size}>>()));

template <typename... Tuples>
struct Cat {
  using type = decltype(std::tuple_cat(std::declval<Tuples>()...));
};

template <template <typename...> typename X, typename T>
struct ExtractAndApply;
template <template <typename...> typename X, typename... Ts>
struct ExtractAndApply<X, std::tuple<Ts...>> {
  using type = typename X<Ts...>::type;
};

template <bool>
struct SelectIf {
  template <typename T>
  using type = std::tuple<T>;
};
template <>
struct SelectIf<false> {
  template <typename T>
  using type = std::tuple<>;
};

//! Trait to select one type or another depending on a boolean. Note that both types must be defined even if not selected.
template <bool ChooseTypeA, typename TypeA, typename TypeB>
struct IfThenElse;
template <typename TypeA, typename TypeB>
struct IfThenElse<true, TypeA, TypeB> {
  using type = TypeA;
};
template <typename TypeA, typename TypeB>
struct IfThenElse<false, TypeA, TypeB> {
  using type = TypeB;
};

//! Whether the template can be specialized with the arguments, e.g. whether their number fits and they satisfy its constraints.
template <template <typename...> typename Template, typename... Args>
concept Specializable = requires { typename Template<Args...>; };

//! Whether constructing a Class from the arguments copies or moves it, i.e. whether they are a single Class. Forwarding
//! constructors exclude these arguments, so that they do not hijack the copy and move constructors: for a non-const lvalue,
//! a forwarding reference is a better match than the const reference of the copy constructor.
template <typename Class, typename... Args>
concept CopiesOrMoves = sizeof...(Args) == 1 && (std::same_as<std::remove_cvref_t<Args>, Class> && ...);

//! Whether T is a specialization of Template. An alias template is only recognized if it passes its arguments on unchanged, since
//! the arguments of an alias cannot be deduced: e.g. a Quantity is a Quantities with other arguments (see IsQuantity).
template <typename T, template <typename...> typename Template>
struct IsSpecialization : std::false_type {};
// Template2<Args...> is only formed if it is valid.
template <template <typename...> typename Template1, template <typename...> typename Template2, typename... Args>
  requires Specializable<Template2, Args...>
struct IsSpecialization<Template1<Args...>, Template2> : std::is_same<Template1<Args...>, Template2<Args...>> {};
template <int Start, int End, int Increment, typename Tuple, typename IndexSequence>
struct GetSubsetImpl;
template <int Start, int End, int Increment, typename... Ts, size_t... Is>
struct GetSubsetImpl<Start, End, Increment, std::tuple<Ts...>, std::index_sequence<Is...>> {
  using type = typename Cat<typename SelectIf<(Is >= Start) && (Is < End) && ((Is - Start) % Increment == 0)>::template type<Ts>...>::type;
};

template <int Start, int End, int Increment, typename Tuple>
using GetSubset = GetSubsetImpl<Start, End, Increment, Tuple, std::make_index_sequence<std::tuple_size<Tuple>::value>>;

template <typename T, typename... Ts>
inline constexpr bool areSame = std::conjunction_v<std::is_same<T, Ts>...>;

//! Whether an arithmetic scalar of the type ScalarT_ is converted into the value type ValueT_: if their common type (the type of
//! their sum in C++) is the value type, e.g. an int scalar with double values, but not a double scalar with int or float values,
//! nor an unsigned scalar with int values, whose sum would be unsigned. The scalars of operations, e.g. 2 * v, and the elements
//! that values are constructed from or that set() sets follow this rule.
template <typename ScalarT_, typename ValueT_>
inline constexpr bool isConvertedToValueType = std::is_same_v<std::common_type_t<ScalarT_, ValueT_>, ValueT_>;

template <typename... Ts>
struct IsHomogeneous {
  static constexpr bool value = areSame<Ts...>;
};
template <typename... Ts>
struct IsHomogeneous<std::tuple<Ts...>> {
  static constexpr bool value = IsHomogeneous<Ts...>::value;
};

}  // namespace internal

//! Wrapper for partial specializations of trait for values types.
//! \ingroup backend_interface
template <typename T>
struct ValueType;

//! Type wrapper which is used to access traits partially specialized in the implementation header files.
//! \ingroup backend_interface
template <typename Implementation>
struct AccessImplementation;

namespace internal {

//! A base of the class templates of the curiously recurring template pattern (CRTP), e.g. ActiveTransformation<DerivedT_>, whose
//! argument DerivedT_ derives from them: derived() is the object as a DerivedT_. It derives from BaseT_, their other base, e.g.
//! Transformation<DerivedT_>, so that their empty bases form a chain: MSVC does not optimize away several empty bases of a class,
//! which would make every DerivedT_ larger than its members (see TestTransformation.HasNoVirtualTable).
template <typename DerivedT_, typename BaseT_>
class Crtp : public BaseT_ {
 protected:
  const DerivedT_& derived() const { return static_cast<const DerivedT_&>(*this); }
};

}  // namespace internal

//! Applies the comma operator from left to right: applyCommas(a, b, c) evaluates ((a, b), c). The backends use it for the
//! comma initializers of their libraries, e.g. (matrix << 1), 2, 3 with Eigen. All temporaries live until the end of the
//! expression.
//! \ingroup backend_interface
template <typename First, typename... Rest>
void applyCommas(First&& first, Rest&&... rest) {
  static_cast<void>((std::forward<First>(first), ..., std::forward<Rest>(rest)));
}

}  // namespace wuzp
