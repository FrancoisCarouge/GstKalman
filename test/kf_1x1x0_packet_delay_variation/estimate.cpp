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

#include "feedback.hpp"

#include <fcarouge/kalman.hpp>
#include <gst/check/gstharness.h>
#include <gst/gst.h>
#include <kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.hpp>
#include <mp-units/math.h>
#include <mp-units/systems/si.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <memory>
#include <optional>
#include <ranges>
#include <vector>

namespace fcarouge::test {
namespace {
//! @test Verifies the element estimates the variation of the delay and the
//! jitter as the filter does, from the last packets of each group, and from the
//! shortest time between the last thirty groups: for groups of three packets,
//! which two feedbacks share, at varying intervals.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  using packet_delay_variation::delay_variation;
  using packet_delay_variation::duration;
  using packet_delay_variation::variation;
  using mp_units::si::unit_symbols::ms;
  using mp_units::si::unit_symbols::ns;

  packet_delay_variation::filter filter{
      state{0. * delay_variation[ms]}, output<variation>,
      estimate_uncertainty{0.1 * pow<2>(delay_variation[ms])},
      process_uncertainty{0.001 * pow<2>(delay_variation[ms])},
      output_uncertainty{1. * pow<2>(delay_variation[ms])}};
  std::vector<duration> intervals;

  const auto near{[](double value, variation expected) -> bool {
    return abs((value * delay_variation[ms]) - expected) <
           1e-9 * delay_variation[ms];
  }};
  const auto elapsed{[](GstClockTime start, GstClockTime stop) -> duration {
    return static_cast<double>(stop - start) * ns;
  }};

  // The clock of the receiver is an hour ahead.
  packet_times first{.sent = GST_SECOND, .received = 3601 * GST_SECOND};
  std::optional<packet_times> previous;

  for (guint64 group{0}; group < 100; ++group) {
    const packet_times second{.sent = first.sent + GST_MSECOND,
                              .received = first.received + GST_MSECOND};
    const packet_times last{.sent = second.sent + GST_MSECOND,
                            .received = second.received + (2 * GST_MSECOND)};

    // Every 20, 30, or 40 ms, but for a shorter time, once, and up to 2.5 ms
    // earlier or later.
    const GstClockTime interval{(group == 20 ? 8 : 20 + (10 * (group % 3))) *
                                GST_MSECOND};
    const GstClockTime arrival{interval +
                               ((group * 7 % 11) * 500 * GST_USECOND) -
                               (2500 * GST_USECOND)};
    const packet_times next{.sent = last.sent + interval,
                            .received = last.received + arrival};

    report(harness.get(), std::array{second, last, next});

    if (previous) {
      const duration departing{elapsed(previous->sent, last.sent)};
      const duration arriving{elapsed(previous->received, last.received)};
      const variation measured{arriving - departing};
      intervals.push_back(departing);

      filter.predict();
      filter.r(packet_delay_variation::jitter(
          filter.r(), measured - filter.x(),
          std::ranges::min(intervals | std::views::reverse |
                           std::views::take(30))));
      filter.update(measured);
      assert(filter.x() != 0. * delay_variation[ms]);
    }

    assert(near(read(harness.get(), "variation"), filter.x()));
    assert(near(read(harness.get(), "jitter"), sqrt(filter.r())));

    previous = last;
    first = next;
  }

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
