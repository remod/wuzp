#pragma once

#include "wuzp/trafo/ActiveProperRigidTransformationTemplate.hpp"
#include "wuzp/trafo/ActiveSpatialRotation.hpp"
#include "wuzp/trafo/ActiveTranslation.hpp"

namespace wuzp {

//! \addtogroup transformations
//! @{

//! The active proper rigid transformation of a rotation and a spatial translation, which first rotates, then translates:
//! x -> R x + t (see ActiveProperRigidTransformationTemplate).
template <int DimensionV_, template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveProperRigidTransformation =
    ActiveProperRigidTransformationTemplate<CoordinateSystemT_, ActiveSpatialRotation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_>,
                                            ActiveSpatialTranslation<DimensionV_, ValuesT_, ValueT_, CoordinateSystemT_>>;
//! A two-dimensional ActiveProperRigidTransformation, in the plane.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveProperRigidTransformation2 = ActiveProperRigidTransformation<2, ValuesT_, ValueT_, CoordinateSystemT_>;
//! A three-dimensional ActiveProperRigidTransformation, in space.
template <template <typename, int, int> typename ValuesT_, typename ValueT_, typename CoordinateSystemT_>
using ActiveProperRigidTransformation3 = ActiveProperRigidTransformation<3, ValuesT_, ValueT_, CoordinateSystemT_>;

//! @}

}  // namespace wuzp
