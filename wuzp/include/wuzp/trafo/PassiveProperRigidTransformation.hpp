#pragma once

#include "wuzp/trafo/PassiveProperRigidTransformationTemplate.hpp"
#include "wuzp/trafo/PassiveSpatialRotation.hpp"
#include "wuzp/trafo/PassiveTranslation.hpp"
#include "wuzp/trafo/internal/intermediate_coordinate_system.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

//! The passive proper rigid transformation of a rotation and a spatial translation from From to To, which first rotates, then
//! translates: p -> R p + t (see PassiveProperRigidTransformationTemplate).
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using PassiveProperRigidTransformation = PassiveProperRigidTransformationTemplate<
    FromT_, ToT_, PassiveSpatialRotation<DimensionV_, ValuesT_, ValueT_, FromT_, internal::Intermediate<FromT_, ToT_>>,
    PassiveSpatialTranslation<DimensionV_, ValuesT_, ValueT_, internal::Intermediate<FromT_, ToT_>, ToT_>>;
//! A two-dimensional PassiveProperRigidTransformation, in the plane.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using PassiveProperRigidTransformation2 = PassiveProperRigidTransformation<2, ValuesT_, ValueT_, FromT_, ToT_>;
//! A three-dimensional PassiveProperRigidTransformation, in space, e.g. X_AB of Drake for From = B and To = A.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename FromT_, typename ToT_>
using PassiveProperRigidTransformation3 = PassiveProperRigidTransformation<3, ValuesT_, ValueT_, FromT_, ToT_>;

//! @}

}  // namespace wuzp
