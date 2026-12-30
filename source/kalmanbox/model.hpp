/*  __          _      __  __          _   _
| |/ /    /\   | |    |  \/  |   /\   | \ | |
| ' /    /  \  | |    | \  / |  /  \  |  \| |
|  <    / /\ \ | |    | |\/| | / /\ \ | . ` |
| . \  / ____ \| |____| |  | |/ ____ \| |\  |
|_|\_\/_/    \_\______|_|  |_/_/    \_\_| \_|

GStreamer Kalman Filter Video Plugin
Version 0.1.0
https://github.com/FrancoisCarouge/GstKalman

SPDX-License-Identifier: Unlicense

This is free and unencumbered software released into the public domain.

Anyone is free to copy, modify, publish, use, compile, sell, or
distribute this software, either in source code form or as a compiled
binary, for any purpose, commercial or non-commercial, and by any
means.

In jurisdictions that recognize copyright laws, the author or authors
of this software dedicate any and all copyright interest in the
software to the public domain. We make this dedication for the benefit
of the public at large and to the detriment of our heirs and
successors. We intend this dedication to be an overt act of
relinquishment in perpetuity of all present and future rights to this
software under copyright law.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.

For more information, please refer to <https://unlicense.org> */

#ifndef KALMANBOX_MODEL_HPP
#define KALMANBOX_MODEL_HPP

//! @file
//!
//! @brief The model of the `kalmanbox` element: the filter of a box around an
//! object, in the frames of a video.

#include <fcarouge/kalman.hpp>
#include <fcarouge/linalg.hpp>
#include <mp-units/framework.h>
#include <mp-units/systems/si.h>

#include <tuple>

namespace fcarouge::box {
//! @name Quantities
//!
//! @details The two axes of a frame have a dimension each: nothing converts
//! from one to the other. A size is of another kind than a position of its
//! axis: they convert only explicitly, as half a width does to move from the
//! side of a box to its center.
//! @{

//! @brief The dimension of the horizontal axis of a frame.
inline constexpr struct horizontal_dimension : mp_units::base_dimension<"H"> {
} horizontal_dimension;

//! @brief The dimension of the vertical axis of a frame.
inline constexpr struct vertical_dimension : mp_units::base_dimension<"V"> {
} vertical_dimension;

//! @brief The kind of quantity of a horizontal position, from the left.
inline constexpr struct horizontal
    : mp_units::quantity_spec<horizontal_dimension> {
} horizontal;

//! @brief The kind of quantity of a vertical position, from the top.
inline constexpr struct vertical : mp_units::quantity_spec<vertical_dimension> {
} vertical;

//! @brief The kind of quantity of the width of a box.
inline constexpr struct width
    : mp_units::quantity_spec<horizontal, mp_units::strict_kind> {
} width;

//! @brief The kind of quantity of the height of a box.
inline constexpr struct height
    : mp_units::quantity_spec<vertical, mp_units::strict_kind> {
} height;

//! @brief The unit of the horizontal axis: the width of a pixel.
inline constexpr struct column
    : mp_units::named_unit<"column", mp_units::kind_of<horizontal>> {
} column;

//! @brief The unit of the vertical axis: the height of a pixel.
inline constexpr struct row
    : mp_units::named_unit<"row", mp_units::kind_of<vertical>> {
} row;

using mp_units::si::second;

//! @brief A quantity of the filter.
template <mp_units::Reference auto Reference>
using value = mp_units::quantity<Reference, float>;

//! @brief A quantity which multiplied by one of the reference is a number.
template <mp_units::Reference auto Reference>
using reciprocal = value<mp_units::one / Reference>;

//! @}

//! @name Characteristics
//! @{

//! @brief The state: the position of the center of the box, its size, and their
//! velocities.
using state = typed_sparse_column_vector<
    float, sparse::dense<8, 1>, value<horizontal[column]>, value<vertical[row]>,
    value<width[column]>, value<height[row]>,
    value<horizontal[column] / second>, value<vertical[row] / second>,
    value<width[column] / second>, value<height[row] / second>>;

//! @brief The output: the measured position of the center of the box, and its
//! size.
using output =
    typed_sparse_column_vector<float, sparse::dense<4, 1>,
                               value<horizontal[column]>, value<vertical[row]>,
                               value<width[column]>, value<height[row]>>;

//! @brief The column indexes of the matrices the state is multiplied by.
using reciprocal_state = std::tuple<
    reciprocal<horizontal[column]>, reciprocal<vertical[row]>,
    reciprocal<width[column]>, reciprocal<height[row]>,
    reciprocal<horizontal[column] / second>, reciprocal<vertical[row] / second>,
    reciprocal<width[column] / second>, reciprocal<height[row] / second>>;

//! @brief The uncertainty of the state, initial or of the process: a variance
//! for each of its elements, independent of the others.
using state_noise = typed_sparse_matrix<float, sparse::diagonal<8>,
                                        state::row_indexes, state::row_indexes>;

//! @brief The uncertainty of the output: a variance for each of its elements,
//! independent of the others.
using output_noise =
    typed_sparse_matrix<float, sparse::diagonal<4>, output::row_indexes,
                        output::row_indexes>;

//! @brief The pattern of the state transition: each element of the state gives
//! itself, and each velocity its position or size too.
inline constexpr sparse::pattern motion{sparse::shape<8, 8>,
                                        {{0, 0},
                                         {0, 4},
                                         {1, 1},
                                         {1, 5},
                                         {2, 2},
                                         {2, 6},
                                         {3, 3},
                                         {3, 7},
                                         {4, 4},
                                         {5, 5},
                                         {6, 6},
                                         {7, 7}}};

//! @brief The state transition: a diagonal of ones, and the time elapsed, by
//! which each velocity moves its position or size.
using transition =
    typed_sparse_matrix<float, motion, state::row_indexes, reciprocal_state>;

//! @brief The output model: a diagonal of ones, as the position and the size
//! are measured, and not their velocities.
using observation = typed_sparse_matrix<float, sparse::banded<4, 8, 0, 0>,
                                        output::row_indexes, reciprocal_state>;

//! @}

//! @brief The filter of a box.
//!
//! @details The center and the size of the box move at constant velocities, but
//! for their process uncertainty. The two axes, the position, and the size are
//! independent.
//!
//! @see "BoT-SORT: Robust Associations Multi-Pedestrian Tracking", Aharon et
//! al., 2022, https://arxiv.org/abs/2206.14651, for this state.
using filter = decltype(kalman{
    fcarouge::state{state{}}, fcarouge::output<output>,
    estimate_uncertainty{state_noise{}}, process_uncertainty{state_noise{}},
    output_uncertainty{output_noise{}}, output_model{observation{}},
    state_transition{transition{}}});
} // namespace fcarouge::box

#endif // KALMANBOX_MODEL_HPP
