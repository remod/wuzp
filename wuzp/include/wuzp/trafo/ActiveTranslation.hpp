#pragma once

#include <ostream>
#include <type_traits>
#include <utility>

#include "wuzp/core/Indices.hpp"
#include "wuzp/core/Quantities.hpp"
#include "wuzp/core/Tensor.hpp"
#include "wuzp/core/TypeMatrix.hpp"
#include "wuzp/core/concepts.hpp"
#include "wuzp/core/helpers.hpp"
#include "wuzp/core/traits.hpp"
#include "wuzp/trafo/ActiveTransformation.hpp"
#include "wuzp/trafo/internal/translate.hpp"
#include "wuzp/trafo/traits.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

/**
 * An active translation, which moves points by a vector t, p' = p + t, and leaves vectors, covectors and tensors with two upper
 * indices, e.g. covariances, unchanged (see the conventions in \design{conventions}). Other tensors are rejected, since they may depend on
 * the origin, e.g. an inertia about it (see internal::isTranslationInvariant). It only transforms objects expressed in its
 * coordinate system.
 */
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, AnyCoordinateSystem CoordinateSystemT_,
          typename... UnitsT_>
  requires AnyValueMatrix<ValuesT_>
class ActiveTranslation : public ActiveTransformation<ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>> {
 public:
  using ValueT = ValueT_;
  using ValuesT = ValuesT_<ValueT_, DimensionV_, 1>;
  using UnitsT = TypeMatrix<DimensionV_, 1, UnitsT_...>;
  using QuantitiesT = Quantities<ValuesT, UnitsT>;
  //! The matrix of the value matrix backend, e.g. an Eigen::Array with wuzp_eigen (see getImplementation()).
  using ImplementationT = typename QuantitiesT::ImplementationT;
  using CoordinateSystemT = CoordinateSystemT_;
  using TensorT = Tensor<Indices<Up>, QuantitiesT, CoordinateSystemT, Relative>;

  //! The translation whose vector t is constructed from the arguments, e.g. its components, its tensor or a matrix of the value
  //! matrix backend, e.g. an Eigen::Vector3d with wuzp_eigen (see getImplementation()). Copies and moves are left to the implicit
  //! constructors, see internal::CopiesOrMoves.
  template <typename... Args>
    requires(!internal::CopiesOrMoves<ActiveTranslation, Args...>)
  explicit ActiveTranslation(Args&&... args) : tensor_{std::forward<Args>(args)...} {}

  const TensorT& getTensor() const { return tensor_; }
  //! The components of the translation, like getQuantities() of the linear transformations.
  const QuantitiesT& getQuantities() const { return tensor_.getQuantities(); }
  //! The vector t in the value matrix backend, getQuantities().getImplementation(), e.g. an Eigen::Array with wuzp_eigen, whose
  //! matrix() is an Eigen::Vector3d (see ValuesWrapper::getImplementation()). The constructor takes it back.
  const ImplementationT& getImplementation() const& { return tensor_.getImplementation(); }
  //! The vector of a temporary, e.g. of a composition, is moved out of it, so that it does not refer to the destroyed temporary.
  ImplementationT getImplementation() && { return std::move(tensor_).getImplementation(); }

  //! The inverse translation, by -t.
  ActiveTranslation inverse() const { return ActiveTranslation{-tensor_}; }

  //! Whether both translations, which must be expressed in the same coordinate system, are approximately equal: their vectors are
  //! compared like tensors (see Tensor::isApprox()).
  template <int DimensionOtherV_, template <typename, int, int> typename ValuesOtherT_, typename ValueOtherT_,
            typename CoordinateSystemOtherT_, typename... UnitsOtherT_>
  bool isApprox(const ActiveTranslation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, CoordinateSystemOtherT_, UnitsOtherT_...>& other,
                const ValueT precision = Precision<ValueT>::value()) const {
    return tensor_.isApprox(other.getTensor(), precision);
  }

 private:
  //! The vector t that points are moved by.
  TensorT tensor_;
};

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_,
          typename... UnitsT_>
struct GetCoordinateSystem<ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>> {
  using type = CoordinateSystemT_;
};

// An active translation moves points, leaves vectors, covectors and tensors with two upper indices unchanged, and rejects the
// other tensors (see internal::translate()). It takes the object by a forwarding reference, so that a temporary vector is moved
// rather than copied.
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_,
          typename... UnitsT_, typename IndicesOtherT_, typename QuantitiesOtherT_, typename CoordinateSystemOtherT_,
          typename AbsoluteOtherT_>
struct TransformationTraits<ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>,
                            Tensor<IndicesOtherT_, QuantitiesOtherT_, CoordinateSystemOtherT_, AbsoluteOtherT_>> {
  using ObjectT = Tensor<IndicesOtherT_, QuantitiesOtherT_, CoordinateSystemOtherT_, AbsoluteOtherT_>;
  template <typename ObjectT_>
    requires std::is_same_v<std::remove_cvref_t<ObjectT_>, ObjectT>
  static auto transform(const ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>& transformation,
                        ObjectT_&& object) {
    static_assert(std::is_same_v<CoordinateSystemT_, CoordinateSystemOtherT_>, "Coordinate systems do not match.");
    return internal::translate<CoordinateSystemT_>(std::forward<ObjectT_>(object), transformation.getQuantities());
  }
};

// The conjugation T_t T_s T_-t of a translation by a translation is the translation itself: translations commute.
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_,
          typename... UnitsT_, int DimensionOtherV_, template <typename, int, int> typename ValuesOtherT_, typename ValueOtherT_,
          typename CoordinateSystemOtherT_, typename... UnitsOtherT_>
struct TransformationTraits<ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>,
                            ActiveTranslation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, CoordinateSystemOtherT_, UnitsOtherT_...>> {
  static auto transform(
      const ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>& transformation,
      const ActiveTranslation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, CoordinateSystemOtherT_, UnitsOtherT_...>& object) {
    return ActiveTranslation<DimensionOtherV_, ValuesOtherT_, ValueOtherT_, CoordinateSystemOtherT_, UnitsOtherT_...>(
        transformation.transform(object.getTensor()));
  }
};

// The composition of two translations is the translation by the sum of their vectors, t_lhs + t_rhs.
template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename CoordinateSystemLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename CoordinateSystemRhsT_, typename... UnitsRhsT_>
struct CompositionTraits<ActiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, CoordinateSystemLhsT_, UnitsLhsT_...>,
                         ActiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, CoordinateSystemRhsT_, UnitsRhsT_...>> {
  static auto compose(const ActiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, CoordinateSystemLhsT_, UnitsLhsT_...>& lhs,
                      const ActiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, CoordinateSystemRhsT_, UnitsRhsT_...>& rhs) {
    return ActiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, CoordinateSystemLhsT_, UnitsLhsT_...>{lhs.getTensor() +
                                                                                                            rhs.getTensor()};
  }
};

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename CoordinateSystemLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename CoordinateSystemRhsT_, typename... UnitsRhsT_>
bool operator==(const ActiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, CoordinateSystemLhsT_, UnitsLhsT_...>& lhs,
                const ActiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, CoordinateSystemRhsT_, UnitsRhsT_...>& rhs) {
  return lhs.getTensor() == rhs.getTensor();
}

template <int DimensionLhsV_, template <typename, int, int> typename ValuesLhsT_, typename ValueLhsT_, typename CoordinateSystemLhsT_,
          typename... UnitsLhsT_, int DimensionRhsV_, template <typename, int, int> typename ValuesRhsT_, typename ValueRhsT_,
          typename CoordinateSystemRhsT_, typename... UnitsRhsT_>
bool operator!=(const ActiveTranslation<DimensionLhsV_, ValuesLhsT_, ValueLhsT_, CoordinateSystemLhsT_, UnitsLhsT_...>& lhs,
                const ActiveTranslation<DimensionRhsV_, ValuesRhsT_, ValueRhsT_, CoordinateSystemRhsT_, UnitsRhsT_...>& rhs) {
  return !(lhs == rhs);
}

template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_,
          typename... UnitsT_>
std::ostream& operator<<(std::ostream& lhs, const ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, UnitsT_...>& rhs) {
  lhs << rhs.getTensor();
  return lhs;
}

//! An ActiveTranslation by a vector of the dimension DimensionV_ in the unit Length, m, e.g. a PositionVector.
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveSpatialTranslation =
    ActiveTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_, typename AccessUnits<AccessImplementation<ValueT_>>::Length>;
//! A two-dimensional ActiveSpatialTranslation, in the plane.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveSpatialTranslation2 = ActiveSpatialTranslation<2, ValuesT_, ValueT_, CoordinateSystemT_>;
//! A three-dimensional ActiveSpatialTranslation, in space.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveSpatialTranslation3 = ActiveSpatialTranslation<3, ValuesT_, ValueT_, CoordinateSystemT_>;

//! @}

}  // namespace wuzp
