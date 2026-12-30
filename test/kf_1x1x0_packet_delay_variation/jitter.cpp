/* GStreamer Kalman Filter Video Plugin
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

#include <kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.hpp>
#include <mp-units/math.h>

#include <cassert>

namespace fcarouge::test {
namespace {
using packet_delay_variation::delay_variation;
using packet_delay_variation::ms;

//! @test Verifies the variance of the jitter averages the squares of the
//! innovations by the time elapsed, limits the outliers of either sign, and
//! keeps its minimum.
[[maybe_unused]] const auto test{[] -> int {
  // The variance after an innovation, from 4 ms^2.
  const auto jitter{[](double innovation,
                       double interval) -> packet_delay_variation::variance {
    return packet_delay_variation::jitter(4. * pow<2>(delay_variation[ms]),
                                          innovation * delay_variation[ms],
                                          interval * ms);
  }};
  // The expected variance is in ms^2.
  const auto near{
      [](packet_delay_variation::variance value, double expected) -> bool {
        return abs(value - (expected * pow<2>(delay_variation[ms]))) <
               1e-12 * pow<2>(delay_variation[ms]);
      }};
  constexpr double period{1000. / 30.};

  // As large as the deviation, 2, an innovation keeps the variance.
  assert(near(jitter(2., period), 4.));
  // The last variance weighs 0.99, or its square after twice the time.
  assert(near(jitter(4., period), 4.12));
  assert(near(jitter(4., 2. * period), 4.238'8));
  // Beyond three deviations, 6, an innovation counts for three.
  assert(near(jitter(6., period), 4.32));
  assert(near(jitter(100., period), 4.32));
  assert(near(jitter(-100., period), 4.32));
  // Long after, only the last innovation remains, or the minimum.
  assert(near(jitter(3., 10'000. * period), 9.));
  assert(near(jitter(0., 10'000. * period), 1.));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
