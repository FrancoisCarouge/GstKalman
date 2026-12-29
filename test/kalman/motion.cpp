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
//! @test Verifies the process uncertainty lets each pixel follow a change: with
//! these uncertainties and frame rate, each frame halves the distance to the
//! measurement, however many frames came before.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 4> before{0, 128, 100, 255};
  constexpr std::array<guint8, 4> after{128, 0, 100, 255};
  constexpr std::array<std::array<guint8, 4>, 4> estimates{
      {{64, 64, 100, 255},
       {96, 32, 100, 255},
       {112, 16, 100, 255},
       {120, 8, 100, 255}}};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman p=50 q=1500 r=100"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=1,framerate=30/1");
  const auto filter{[&harness](const std::array<guint8, 4> &frame,
                               const std::array<guint8, 4> &expected) -> void {
    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> output{
        gst_harness_push_and_pull(
            harness.get(), gst_buffer_new_memdup(frame.data(), frame.size())),
        gst_buffer_unref};
    assert(gst_buffer_get_size(output.get()) == expected.size());
    assert(gst_buffer_memcmp(output.get(), 0, expected.data(),
                             expected.size()) == 0);
  }};

  constexpr int still{10};
  for (int frame{0}; frame < still; ++frame) {
    filter(before, before);
  }

  for (const auto &estimate : estimates) {
    filter(after, estimate);
  }

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
