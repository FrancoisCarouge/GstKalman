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

#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <array>
#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the clock of the receiver may jump ahead, by more than a
//! second, as when another receiver takes over: no variation is measured
//! between the packets received before and after, and the estimate continues
//! from those received since. A packet late by less is measured.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  // Each packet is 2 ms later than the one before, and the last five are later
  // by the delay too.
  const auto estimate{[](GstClockTime delay) -> double {
    const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
        gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
    for (guint64 count{0}; count < 10; ++count) {
      report(harness.get(),
             std::array{packet_times{
                 .sent = count * 33 * GST_MSECOND,
                 .received = (count * 35 * GST_MSECOND) +
                             (count < 5 ? 0 * GST_MSECOND : delay)}});
    }

    return read(harness.get(), "variation");
  }};

  // The limit is a second, and the packet is already 2 ms late.
  const double restarted{estimate(GST_SECOND)};
  assert(restarted > 0.);
  assert(restarted < 2.);
  assert(estimate(3600 * GST_SECOND) == restarted);
  assert(estimate(998 * GST_MSECOND) > 2.);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
