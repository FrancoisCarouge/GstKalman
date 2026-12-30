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

#include <fcarouge/kalman.hpp>
#include <kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.hpp>
#include <mp-units/math.h>

#include <algorithm>
#include <cassert>
#include <cmath>

namespace fcarouge::test {
namespace {
using packet_delay_variation::delay_variation;
using packet_delay_variation::ms;

//! @test Verifies the filter estimates the variation of the delay as the
//! equations of the IETF draft do, written here with numbers, for groups of
//! packets at varying intervals, late ones included.
[[maybe_unused]] const auto test{[] -> int {
  packet_delay_variation::filter filter{
      state{0. * delay_variation[ms]},
      output<packet_delay_variation::variation>,
      estimate_uncertainty{0.1 * pow<2>(delay_variation[ms])},
      process_uncertainty{0.001 * pow<2>(delay_variation[ms])},
      output_uncertainty{1. * pow<2>(delay_variation[ms])}};

  // The names of the IETF draft, section 5.3: the estimate m_hat, its variance
  // e_i, that of the state noise q_i, and that of the measurement noise
  // var_v_hat.
  double m_hat{0.};
  double e_i{0.1};
  constexpr double q_i{0.001};
  double var_v_hat{1.};

  const auto near{
      []<typename Quantity>(Quantity value, Quantity expected) -> bool {
        return abs(value - expected) <
               1e-12 * std::max(1. * Quantity::reference, expected);
      }};

  for (int group{1}; group <= 1000; ++group) {
    // Up to 5 ms of variation, and 30 ms for a late group and the next one.
    double d_i{5. * std::sin(group * group)};
    if (group % 100 == 0) {
      d_i += 30.;
    } else if (group % 100 == 1) {
      d_i -= 30.;
    }
    const double interval{20. + (15. * std::cos(group))};

    const double z_i{d_i - m_hat};
    const double f_max{1. / interval};
    const double alpha{std::pow(1. - 0.01, 30. / (1000. * f_max))};
    const double limited{std::min(std::abs(z_i), 3. * std::sqrt(var_v_hat))};
    var_v_hat =
        std::max((alpha * var_v_hat) + ((1. - alpha) * limited * limited), 1.);
    const double gain{(e_i + q_i) / (var_v_hat + (e_i + q_i))};
    m_hat += z_i * gain;
    e_i = (1. - gain) * (e_i + q_i);

    const packet_delay_variation::variation measured{d_i * delay_variation[ms]};
    filter.predict();
    filter.r(packet_delay_variation::jitter(filter.r(), measured - filter.x(),
                                            interval * ms));
    filter.update(measured);

    assert(near(filter.x(), m_hat * delay_variation[ms]));
    assert(near(filter.p(), e_i * pow<2>(delay_variation[ms])));
    assert(near(filter.r(), var_v_hat * pow<2>(delay_variation[ms])));
  }

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
