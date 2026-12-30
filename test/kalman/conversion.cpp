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
//! @test Verifies a change of format starts new filters, even with as many
//! values in the frame: the first frame of each format is unchanged by those
//! before.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 12> frame{0,   64, 128, 200, 254, 255,
                                         100, 50, 25,  12,  6,   3};
  constexpr std::array<guint8, 12> other{255, 128, 64, 0,  100, 200,
                                         1,   2,   4,  80, 160, 32};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman p=100 r=100"), gst_harness_teardown};
  const auto filter{[&harness](const gchar *capabilities,
                               const std::array<guint8, 12> &input) -> void {
    gst_harness_set_src_caps_str(harness.get(), capabilities);

    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> output{
        gst_harness_push_and_pull(
            harness.get(), gst_buffer_new_memdup(input.data(), input.size())),
        gst_buffer_unref};
    assert(gst_buffer_get_size(output.get()) == input.size());
    assert(gst_buffer_memcmp(output.get(), 0, input.data(), input.size()) == 0);
  }};

  filter("video/x-raw,format=RGB,width=4,height=1,framerate=30/1", frame);
  filter("video/x-raw,format=BGR,width=4,height=1,framerate=30/1", other);
  filter("video/x-raw,format=GRAY8,width=4,height=3,framerate=30/1", frame);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
