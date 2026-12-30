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

#include <kalmanbox/model.hpp>

#include <concepts>
#include <cstddef>

namespace fcarouge::test {
namespace {
using box::column;
using box::height;
using box::horizontal;
using box::row;
using box::second;
using box::value;
using box::vertical;
using box::width;

//! @brief A value of the type is the element of the state at the index.
template <typename Type, std::size_t Index>
concept element =
    requires(box::state state, Type value) { state.at<Index>(value); };

//! @brief A value of the type is what a horizontal velocity is multiplied by to
//! give the change of position.
template <typename Type>
concept elapsed = requires(box::transition transition, Type value) {
  transition.at<0, 4>(value);
};

//! @test Verifies the two axes, a position and a size, and a velocity do not
//! mix, while a size becomes a distance of its axis explicitly, and that the
//! structural zeros are not stored.
static_assert(element<value<horizontal[column]>, 0>);
static_assert(not element<value<vertical[row]>, 0>);
static_assert(not element<value<width[column]>, 0>);
static_assert(not element<value<horizontal[column] / second>, 0>);
static_assert(not element<float, 0>);
static_assert(element<value<height[row] / second>, 7>);
static_assert(not element<value<vertical[row] / second>, 7>);
static_assert(elapsed<value<second>>);
static_assert(not elapsed<value<mp_units::one>>);
static_assert(
    not std::convertible_to<value<width[column]>, value<horizontal[column]>>);
static_assert(
    std::constructible_from<value<horizontal[column]>, value<width[column]>>);
static_assert(
    not std::constructible_from<value<vertical[row]>, value<width[column]>>);
static_assert(sizeof(box::state_noise) == 8 * sizeof(float));
static_assert(sizeof(box::output_noise) == 4 * sizeof(float));
static_assert(sizeof(box::transition) == 12 * sizeof(float));
static_assert(sizeof(box::observation) == 4 * sizeof(float));
} // namespace
} // namespace fcarouge::test
