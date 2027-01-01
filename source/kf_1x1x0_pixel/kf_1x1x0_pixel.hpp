/* GStreamer Kalman Filters Plugin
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

#ifndef KF_1X1X0_PIXEL_HPP
#define KF_1X1X0_PIXEL_HPP

//! @file
//!
//! @brief The model of the `kalman` element: the filter of the intensity of a
//! pixel.

#include <fcarouge/kalman.hpp>
#include <fcarouge/kalman_mp_units.hpp>
#include <mp-units/framework.h>

namespace fcarouge {
//! @brief The dimension of the intensity of a pixel, on its own: an intensity
//! is neither a number, a position, nor a duration.
inline constexpr struct intensity_dimension : mp_units::base_dimension<"V"> {
} intensity_dimension;

//! @brief The kind of quantity of the intensity of a pixel.
inline constexpr struct pixel_intensity
    : mp_units::quantity_spec<intensity_dimension> {
} pixel_intensity;

//! @brief The unit of the intensity of a pixel: the difference of two
//! consecutive integers of its format.
inline constexpr struct level
    : mp_units::named_unit<"level", mp_units::kind_of<pixel_intensity>> {
} level;

//! @brief The intensity of a pixel: its luma, one of its colors, or its
//! transparency.
using intensity = mp_units::quantity<pixel_intensity[level], float>;

//! @brief The variance of the intensity of a pixel.
using intensity_variance =
    mp_units::quantity<pow<2>(pixel_intensity[level]), float>;

//! @brief The filter of the intensity of a pixel.
//!
//! @details The intensity is constant, but for its process uncertainty: a
//! prediction keeps the estimate, and adds to its uncertainty, in proportion to
//! the time elapsed: a random walk. Without process uncertainty, the estimate
//! is the average of the measurements and of the initial value, each weighted
//! by the inverse of its variance.
//!
//! @see @cite kalman1960, https://doi.org/10.1115/1.3662552
using pixel_filter = decltype(kalman{state{intensity{}}, output<intensity>,
                                     estimate_uncertainty{intensity_variance{}},
                                     process_uncertainty{intensity_variance{}},
                                     output_uncertainty{intensity_variance{}}});
} // namespace fcarouge

#endif // KF_1X1X0_PIXEL_HPP
