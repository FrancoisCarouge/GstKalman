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

#include <fcarouge/kalman.hpp>
#include <kalman/model.hpp>

#include <cassert>

namespace fcarouge::test {
namespace {
using pixel::level;

//! @brief A value of the type is a measurement of the filter.
template <typename Type>
concept measurement =
    requires(pixel::filter filter, Type value) { filter.update(value); };

//! @test Verifies the filter measures the value of a pixel only: neither a
//! number, its variance, nor a duration.
static_assert(measurement<pixel::value>);
static_assert(not measurement<float>);
static_assert(not measurement<pixel::variance>);
static_assert(not measurement<mp_units::quantity<mp_units::si::second, float>>);

//! @test Verifies the prediction keeps the estimate and adds the process
//! uncertainty to its own, and the update then averages the estimate and the
//! measurement, each weighted by the inverse of its variance.
[[maybe_unused]] const auto test{[] -> int {
  // Read when the test runs: the compiler otherwise runs the filter itself, and
  // leaves nothing to the sanitizers nor to the coverage.
  const volatile float measured{128.F};

  pixel::filter filter{state{pixel::state{64.F * level}}, output<pixel::state>,
                       estimate_uncertainty{0.25F * pow<2>(level)},
                       process_uncertainty{0.75F * pow<2>(level)},
                       output_uncertainty{3.F * pow<2>(level)}};

  filter.predict();

  assert(filter.x().at<>() == 64.F * level);
  assert(filter.p() == 1.F * pow<2>(level));

  filter.update(measured * level);

  assert(filter.x().at<>() == 80.F * level);
  assert(filter.p() == 0.75F * pow<2>(level));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
