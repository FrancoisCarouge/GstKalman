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
//! @test Verifies the element takes its properties at the first feedback,
//! whatever they become, and forgets the network when the stream stops: the
//! next one starts anew, from the properties.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> reference{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> other{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  const auto feedback{std::array{
      packet_times{.sent = 100 * GST_MSECOND, .received = 500 * GST_MSECOND},
      packet_times{.sent = 133 * GST_MSECOND, .received = 535 * GST_MSECOND},
      packet_times{.sent = 166 * GST_MSECOND, .received = 570 * GST_MSECOND},
      packet_times{.sent = 199 * GST_MSECOND, .received = 605 * GST_MSECOND},
      packet_times{.sent = 232 * GST_MSECOND, .received = 640 * GST_MSECOND}}};
  const auto configure{[](GstHarness *configured) -> void {
    auto *object{G_OBJECT(configured->element)};
    gst_util_set_object_arg(object, "p", "10");
    gst_util_set_object_arg(object, "q", "1");
    gst_util_set_object_arg(object, "r", "4");
  }};
  const auto same{[&harness](const auto &expected) -> bool {
    return read(harness.get(), "variation") ==
               read(expected.get(), "variation") and
           read(harness.get(), "jitter") == read(expected.get(), "jitter");
  }};

  report(harness.get(), std::span{feedback}.first(3));
  configure(harness.get());
  report(harness.get(), std::span{feedback}.last(2));
  report(reference.get(), feedback);
  assert(read(harness.get(), "variation") > 0.);
  assert(same(reference));

  gst_element_set_state(harness->element, GST_STATE_READY);
  assert(read(harness.get(), "variation") == 0.);
  assert(read(harness.get(), "jitter") == 2.);

  gst_element_set_state(harness->element, GST_STATE_PLAYING);
  report(harness.get(), feedback);
  configure(other.get());
  report(other.get(), feedback);
  assert(not same(reference));
  assert(same(other));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
