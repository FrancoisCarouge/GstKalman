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
//! @test Verifies the clock of the receiver may start again: no variation is
//! measured between the packets received before and after, and the estimate
//! continues from those received since.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> reference{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  // Each packet is 2 ms later than the one before. The clock starts again after
  // five packets, which give three variations, as do the next five: as many as
  // eight packets in a row.
  report(harness.get(),
         std::array{packet_times{.sent = 100 * GST_MSECOND,
                                 .received = 500 * GST_MSECOND},
                    packet_times{.sent = 133 * GST_MSECOND,
                                 .received = 535 * GST_MSECOND},
                    packet_times{.sent = 166 * GST_MSECOND,
                                 .received = 570 * GST_MSECOND},
                    packet_times{.sent = 199 * GST_MSECOND,
                                 .received = 605 * GST_MSECOND},
                    packet_times{.sent = 232 * GST_MSECOND,
                                 .received = 640 * GST_MSECOND}});
  report(
      harness.get(),
      std::array{
          packet_times{.sent = 265 * GST_MSECOND, .received = 10 * GST_MSECOND},
          packet_times{.sent = 298 * GST_MSECOND, .received = 45 * GST_MSECOND},
          packet_times{.sent = 331 * GST_MSECOND, .received = 80 * GST_MSECOND},
          packet_times{.sent = 364 * GST_MSECOND,
                       .received = 115 * GST_MSECOND},
          packet_times{.sent = 397 * GST_MSECOND,
                       .received = 150 * GST_MSECOND}});
  report(reference.get(),
         std::array{packet_times{.sent = 100 * GST_MSECOND,
                                 .received = 500 * GST_MSECOND},
                    packet_times{.sent = 133 * GST_MSECOND,
                                 .received = 535 * GST_MSECOND},
                    packet_times{.sent = 166 * GST_MSECOND,
                                 .received = 570 * GST_MSECOND},
                    packet_times{.sent = 199 * GST_MSECOND,
                                 .received = 605 * GST_MSECOND},
                    packet_times{.sent = 232 * GST_MSECOND,
                                 .received = 640 * GST_MSECOND},
                    packet_times{.sent = 265 * GST_MSECOND,
                                 .received = 675 * GST_MSECOND},
                    packet_times{.sent = 298 * GST_MSECOND,
                                 .received = 710 * GST_MSECOND},
                    packet_times{.sent = 331 * GST_MSECOND,
                                 .received = 745 * GST_MSECOND}});

  assert(read(harness.get(), "variation") != 0.);
  assert(read(harness.get(), "variation") ==
         read(reference.get(), "variation"));
  assert(read(harness.get(), "jitter") == read(reference.get(), "jitter"));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
