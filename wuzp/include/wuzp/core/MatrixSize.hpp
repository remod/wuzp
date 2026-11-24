#pragma once

#include <algorithm>
#include <type_traits>
#include <utility>

#include "wuzp/core/traits.hpp"

namespace wuzp {

//! The size of a matrix, MatrixSize<RowsV_, ColsV_>, e.g. MatrixSize<3, 1> for a column of three elements: the size of a
//! ValuesWrapper and of a TypeMatrix.
//! \ingroup value_matrices backend_interface
template <int... SizesV_>
struct MatrixSize {
  using SizesT = std::integer_sequence<int, SizesV_...>;
  static constexpr int NumElementsV = std::integral_constant<int, (SizesV_ * ...)>::value;
};

template <int RowsV_, int ColsV_>
struct Rows<MatrixSize<RowsV_, ColsV_>> {
  static constexpr int value = RowsV_;
};

template <int RowsV_, int ColsV_>
struct Cols<MatrixSize<RowsV_, ColsV_>> {
  static constexpr int value = ColsV_;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct Sum<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == RowsRhsV_, "Number of rows do not match.");
  static_assert(ColsLhsV_ == ColsRhsV_, "Number of cols do not match.");
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct Difference<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == RowsRhsV_, "Number of rows do not match.");
  static_assert(ColsLhsV_ == ColsRhsV_, "Number of cols do not match.");
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};

// Product of 1x1 matrix and 1x1 matrix.
template <>
struct Product<MatrixSize<1, 1>, MatrixSize<1, 1>> {
  using type = MatrixSize<1, 1>;
};
// Product of matrix and 1x1 matrix.
template <int RowsLhsV_, int ColsLhsV_>
struct Product<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<1, 1>> {
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};
// Product of 1x1 matrix and matrix.
template <int RowsRhsV_, int ColsRhsV_>
struct Product<MatrixSize<1, 1>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  using type = typename Product<MatrixSize<RowsRhsV_, ColsRhsV_>, MatrixSize<1, 1>>::type;
};
// Product of matrix and matrix.
template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct Product<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == RowsRhsV_, "Number of rows do not match.");
  static_assert(ColsLhsV_ == ColsRhsV_, "Number of cols do not match.");
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct InnerProduct<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(ColsLhsV_ == RowsRhsV_, "Number of LHS cols does not match number of RHS rows.");
  using type = MatrixSize<RowsLhsV_, ColsRhsV_>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct OuterProduct<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(std::min(RowsLhsV_, RowsRhsV_) <= 1,
                "Hypermatrices are not supported. At least one of the matrices must be a scalar or a vector.");
  static_assert(std::min(ColsLhsV_, ColsRhsV_) <= 1,
                "Hypermatrices are not supported. At least one of the matrices must be a scalar or a vector.");
  using type = MatrixSize<RowsLhsV_ + RowsRhsV_ - 1, ColsLhsV_ + ColsRhsV_ - 1>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct DotProduct<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == RowsRhsV_, "Matrix sizes do not match.");
  static_assert(ColsLhsV_ == 1, "Dot product is only defined for vectors.");
  static_assert(ColsRhsV_ == 1, "Dot product is only defined for vectors.");
  using type = MatrixSize<1, 1>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct CrossProduct<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == 3 && RowsRhsV_ == 3 && ColsLhsV_ == 1 && ColsRhsV_ == 1,
                "Cross product is only defined for three-dimensional vectors.");
  using type = MatrixSize<3, 1>;
};

template <int RowsLhsV_, int ColsLhsV_, int RowsRhsV_, int ColsRhsV_>
struct Division<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<RowsRhsV_, ColsRhsV_>> {
  static_assert(RowsLhsV_ == RowsRhsV_, "Number of rows do not match.");
  static_assert(ColsLhsV_ == ColsRhsV_, "Number of cols do not match.");
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};
template <int RowsLhsV_, int ColsLhsV_>
struct Division<MatrixSize<RowsLhsV_, ColsLhsV_>, MatrixSize<1, 1>> {
  using type = MatrixSize<RowsLhsV_, ColsLhsV_>;
};

template <int RowsV_, int ColsV_>
struct Transpose<MatrixSize<RowsV_, ColsV_>> {
  using type = MatrixSize<ColsV_, RowsV_>;
};

//! The size of the matrix inverse. The elementwise reciprocal keeps the size of any matrix.
template <int RowsV_, int ColsV_>
struct Inverse<MatrixSize<RowsV_, ColsV_>> {
  static_assert(RowsV_ == ColsV_, "Matrix is not square.");
  using type = MatrixSize<RowsV_, ColsV_>;
};

template <int RowsV_, int ColsV_, int BlockRowIdV_, int BlockColIdV_, int BlockRowsV_, int BlockColsV_>
struct Block<MatrixSize<RowsV_, ColsV_>, BlockRowIdV_, BlockColIdV_, BlockRowsV_, BlockColsV_> {
  static_assert(BlockRowIdV_ >= 0 && BlockColIdV_ >= 0, "Block top left corner is out of range.");
  static_assert(BlockRowIdV_ + BlockRowsV_ <= RowsV_ && BlockColIdV_ + BlockColsV_ <= ColsV_, "Block bottom right corner is out of range.");
  using type = MatrixSize<BlockRowsV_, BlockColsV_>;
};

namespace internal {

//! Rejects an element outside a matrix of the size MatrixSizeT_, with the same messages for the values (see ValuesWrapper::get())
//! and the units (see Element<TypeMatrixImpl<...>>): `static_assert(RequireElementInRange<MatrixSizeT_, RowIdV_, ColIdV_>::value)`.
//! The value is always true, so that an element out of range fails with these messages only.
template <typename MatrixSizeT_, int RowIdV_, int ColIdV_>
struct RequireElementInRange {
  static_assert(RowIdV_ >= 0 && RowIdV_ < Rows<MatrixSizeT_>::value, "Element row id is out of range.");
  static_assert(ColIdV_ >= 0 && ColIdV_ < Cols<MatrixSizeT_>::value, "Element columns id is out of range.");
  static constexpr bool value = true;
};

//! The row of the element with the single index id of an object of dimension 0 or 1, a column or a row, e.g. a vector or a
//! covector: the index is the row of a column and the column of a row, like the single index of vectors in Eigen, v(i) and v[i]
//! (https://eigen.tuxfamily.org/dox/group__TutorialMatrixClass.html, "Coefficient accessors"), and like the index of a vector,
//! a column, and of a covector, a row, in Carroll's notation (Lecture Notes on General Relativity,
//! https://arxiv.org/abs/gr-qc/9712019, eq. 1.39). The only element of a 1x1 object, e.g. a one-dimensional vector or point,
//! has the index 0, like v(0) of a 1x1 matrix in Eigen, so that code that is generic over the dimension also works in one
//! dimension.
template <typename ObjectT_>
constexpr int vectorElementRowId(const int id) {
  return Cols<ObjectT_>::value == 1 ? id : 0;
}

//! The column of the element with the single index id of an object of dimension 0 or 1 (see vectorElementRowId()).
template <typename ObjectT_>
constexpr int vectorElementColId(const int id) {
  return Cols<ObjectT_>::value == 1 ? 0 : id;
}

}  // namespace internal

}  // namespace wuzp
