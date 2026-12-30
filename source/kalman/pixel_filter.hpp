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

#ifndef KALMAN_PIXEL_FILTER_HPP
#define KALMAN_PIXEL_FILTER_HPP

//! @file
//!
//! @brief The model of the `kalman` element: the filter of the value of a
//! pixel.

#include <fcarouge/kalman.hpp>
#include <fcarouge/linalg.hpp>
#include <mp-units/framework.h>

namespace fcarouge::pixel {
//! @brief The dimension of the value of a pixel, on its own: a value is neither
//! a number, a position, nor a duration.
inline constexpr struct dimension : mp_units::base_dimension<"V"> {
} dimension;

//! @brief The kind of quantity of the value of a pixel.
inline constexpr struct intensity : mp_units::quantity_spec<dimension> {
} intensity;

//! @brief The unit of the value of a pixel: the difference of two consecutive
//! integers of its format.
inline constexpr struct level
    : mp_units::named_unit<"level", mp_units::kind_of<intensity>> {
} level;

//! @brief The value of a pixel.
using value = mp_units::quantity<intensity[level], float>;

//! @brief The variance of the value of a pixel.
using variance = mp_units::quantity<pow<2>(intensity[level]), float>;

//! @brief The time elapsed between two frames.
using duration = mp_units::quantity<mp_units::si::second, float>;

//! @brief The variance that the value of a pixel gains by unit of time.
using variance_rate =
    mp_units::quantity<pow<2>(intensity[level]) / mp_units::si::second, float>;

//! @brief The state, and the output, of the filter: the value of the pixel.
using state = typed_sparse_column_vector<float, sparse::dense<1, 1>, value>;

//! @brief The filter of the value of a pixel.
//!
//! @details The value is constant, but for its process uncertainty: a
//! prediction keeps the estimate, and adds to its uncertainty, in proportion to
//! the time elapsed: a random walk. Without process uncertainty, the estimate
//! is the average of the measurements and of the initial value, each weighted
//! by the inverse of its variance.
using filter = decltype(kalman{
    fcarouge::state{state{}}, output<state>, estimate_uncertainty{variance{}},
    process_uncertainty{variance{}}, output_uncertainty{variance{}}});
} // namespace fcarouge::pixel

#endif // KALMAN_PIXEL_FILTER_HPP
