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

#include <glib-object.h>
#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <array>
#include <cassert>
#include <memory>
#include <span>

namespace fcarouge::test {
namespace {
//! @test Verifies the element ignores a feedback which does not describe its
//! packets, and lets it through: without them, of another type, or without
//! their times.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  // The framework reports the wrong use of a value: it then ends the test.
  g_log_set_always_fatal(G_LOG_LEVEL_CRITICAL);

  const auto passes{[&harness](GstStructure *structure) -> bool {
    auto *event{gst_event_new_custom(GST_EVENT_CUSTOM_UPSTREAM, structure)};
    const auto received{gst_harness_upstream_events_received(harness.get())};
    gst_harness_push_upstream_event(harness.get(), event);
    return gst_harness_upstream_events_received(harness.get()) == received + 1;
  }};

  assert(passes(gst_structure_new_empty("RTPTWCCPackets")));
  assert(passes(
      gst_structure_new_from_string("RTPTWCCPackets, packets=(uint)3;")));

  report(harness.get(), std::span<const packet_times>{});

  std::array<GValue, 3> values{};
  g_value_init(&values.at(0), G_TYPE_UINT);
  g_value_init(&values.at(1), GST_TYPE_STRUCTURE);
  g_value_init(&values.at(2), GST_TYPE_STRUCTURE);
  g_value_take_boxed(&values.at(2), gst_structure_new_empty("RTPTWCCPacket"));
  report(harness.get(), values);
  g_value_unset(&values.at(2));

  assert(read(harness.get(), "variation") == 0.);
  assert(read(harness.get(), "jitter") == 1.);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
