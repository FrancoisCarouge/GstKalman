/*  __          _      __  __          _   _
| |/ /    /\   | |    |  \/  |   /\   | \ | |
| ' /    /  \  | |    | \  / |  /  \  |  \| |
|  <    / /\ \ | |    | |\/| | / /\ \ | . ` |
| . \  / ____ \| |____| |  | |/ ____ \| |\  |
|_|\_\/_/    \_\______|_|  |_/_/    \_\_| \_|

GStreamer Kalman Filter Video Plugin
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

#include <array>
#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the process uncertainty is that of the time elapsed between
//! two frames, from their timestamps, whatever the frame rate: the longer the
//! time, the closer the estimate to the measurement.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman p=50 q=50 r=100"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=1,framerate=30/1");
  const auto filter{[&harness](GstClockTime time, guint8 pixel) -> guint8 {
    const std::array<guint8, 4> frame{pixel, pixel, pixel, pixel};
    auto *const input{gst_buffer_new_memdup(frame.data(), frame.size())};
    GST_BUFFER_PTS(input) = time;
    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> output{
        gst_harness_push_and_pull(harness.get(), input), gst_buffer_unref};
    guint8 estimate{0};
    assert(gst_buffer_extract(output.get(), 0, &estimate, 1) == 1);

    return estimate;
  }};

  // The estimate uncertainty is 50, then 100 after a second: half the way.
  assert(filter(0, 0) == 0);
  assert(filter(GST_SECOND, 128) == 64);

  // It is 50 again, then 300 after five seconds: three quarters of the way.
  assert(filter(6 * GST_SECOND, 128) == 112);

  // It is 75, and still is at the same time: three sevenths of the way.
  assert(filter(6 * GST_SECOND, 0) == 64);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
