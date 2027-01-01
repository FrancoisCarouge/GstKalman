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
#include <vector>

namespace fcarouge::test {
namespace {
//! @test Verifies the element notifies the application of its results at each
//! feedback which updates them, once, and not at the others: the application
//! can read them from the notification.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  std::vector<double> variations;
  std::vector<double> jitters;
  using handler = void (*)(GObject *, GParamSpec *, gpointer);
  constexpr handler append{
      [](GObject *object, GParamSpec *specification, gpointer data) -> void {
        GValue value{};
        g_object_get_property(object, specification->name, &value);
        static_cast<std::vector<double> *>(data)->push_back(
            g_value_get_double(&value));
      }};
  g_signal_connect_data(harness->element, "notify::variation",
                        G_CALLBACK(append), &variations, nullptr,
                        G_CONNECT_DEFAULT);
  g_signal_connect_data(harness->element, "notify::jitter", G_CALLBACK(append),
                        &jitters, nullptr, G_CONNECT_DEFAULT);

  // The third packet completes the second group, the first one measured.
  report(harness.get(),
         std::array{packet_times{.sent = 100 * GST_MSECOND,
                                 .received = 500 * GST_MSECOND},
                    packet_times{.sent = 133 * GST_MSECOND,
                                 .received = 535 * GST_MSECOND}});
  assert(variations.empty());
  assert(jitters.empty());

  report(harness.get(),
         std::array{packet_times{.sent = 166 * GST_MSECOND,
                                 .received = 570 * GST_MSECOND},
                    packet_times{.sent = 199 * GST_MSECOND,
                                 .received = 605 * GST_MSECOND},
                    packet_times{.sent = 232 * GST_MSECOND,
                                 .received = 640 * GST_MSECOND}});
  assert(variations == std::vector{read(harness.get(), "variation")});
  assert(jitters == std::vector{read(harness.get(), "jitter")});
  assert(variations.front() > 0.);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
