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
//! @test Verifies a group lasts 5 ms at most, from its first packet to its last
//! one, when the sender spreads its packets evenly: as if the last packet of
//! each group was alone.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> reference{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  // Each packet leaves 2 ms after the one before: three make a group.
  report(harness.get(),
         std::array{packet_times{.sent = 100 * GST_MSECOND,
                                 .received = 500 * GST_MSECOND},
                    packet_times{.sent = 102 * GST_MSECOND,
                                 .received = 503 * GST_MSECOND},
                    packet_times{.sent = 104 * GST_MSECOND,
                                 .received = 506 * GST_MSECOND},
                    packet_times{.sent = 106 * GST_MSECOND,
                                 .received = 509 * GST_MSECOND},
                    packet_times{.sent = 108 * GST_MSECOND,
                                 .received = 512 * GST_MSECOND},
                    packet_times{.sent = 110 * GST_MSECOND,
                                 .received = 515 * GST_MSECOND},
                    packet_times{.sent = 112 * GST_MSECOND,
                                 .received = 518 * GST_MSECOND},
                    packet_times{.sent = 114 * GST_MSECOND,
                                 .received = 521 * GST_MSECOND},
                    packet_times{.sent = 116 * GST_MSECOND,
                                 .received = 524 * GST_MSECOND},
                    packet_times{.sent = 118 * GST_MSECOND,
                                 .received = 527 * GST_MSECOND},
                    packet_times{.sent = 120 * GST_MSECOND,
                                 .received = 530 * GST_MSECOND},
                    packet_times{.sent = 122 * GST_MSECOND,
                                 .received = 533 * GST_MSECOND},
                    packet_times{.sent = 124 * GST_MSECOND,
                                 .received = 536 * GST_MSECOND},
                    packet_times{.sent = 126 * GST_MSECOND,
                                 .received = 539 * GST_MSECOND},
                    packet_times{.sent = 128 * GST_MSECOND,
                                 .received = 542 * GST_MSECOND}});
  report(reference.get(),
         std::array{packet_times{.sent = 104 * GST_MSECOND,
                                 .received = 506 * GST_MSECOND},
                    packet_times{.sent = 110 * GST_MSECOND,
                                 .received = 515 * GST_MSECOND},
                    packet_times{.sent = 116 * GST_MSECOND,
                                 .received = 524 * GST_MSECOND},
                    packet_times{.sent = 122 * GST_MSECOND,
                                 .received = 533 * GST_MSECOND},
                    packet_times{.sent = 128 * GST_MSECOND,
                                 .received = 542 * GST_MSECOND}});

  assert(read(harness.get(), "variation") != 0.);
  assert(read(harness.get(), "variation") ==
         read(reference.get(), "variation"));
  assert(read(harness.get(), "jitter") == read(reference.get(), "jitter"));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
