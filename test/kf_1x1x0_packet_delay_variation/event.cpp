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

#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the events which go upstream pass through the element, the
//! same ones: the feedback, and any other.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  const auto passes{[&harness](GstEvent *event) -> bool {
    while (gst_harness_upstream_events_in_queue(harness.get()) > 0) {
      gst_event_unref(gst_harness_pull_upstream_event(harness.get()));
    }
    gst_harness_push_upstream_event(harness.get(), event);
    const std::unique_ptr<GstEvent, decltype(&gst_event_unref)> passed{
        gst_harness_try_pull_upstream_event(harness.get()), gst_event_unref};
    return passed.get() == event;
  }};

  assert(passes(gst_event_new_custom(
      GST_EVENT_CUSTOM_UPSTREAM, gst_structure_new_empty("RTPTWCCPackets"))));
  assert(passes(gst_event_new_custom(GST_EVENT_CUSTOM_UPSTREAM,
                                     gst_structure_new_empty("RTPTWCCStats"))));
  assert(passes(gst_event_new_reconfigure()));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
