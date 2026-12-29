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
//! @test Verifies each pixel is filtered, and the padding of the rows is left
//! as it is, when the width of the frame is not a multiple of four.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  // Five pixels then three bytes of padding for each row.
  constexpr std::array<guint8, 24> first{0,   64,  64, 128, 200, 1, 2, 3,
                                         254, 255, 0,  10,  20,  4, 5, 6,
                                         30,  40,  50, 60,  70,  7, 8, 9};
  constexpr std::array<guint8, 24> second{64, 0,   128, 64, 100, 11, 12, 13,
                                          0,  255, 100, 20, 40,  14, 15, 16,
                                          50, 60,  70,  80, 90,  17, 18, 19};
  constexpr std::array<guint8, 24> average{32,  32,  96, 96, 150, 11, 12, 13,
                                           127, 255, 50, 15, 30,  14, 15, 16,
                                           40,  50,  60, 70, 80,  17, 18, 19};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman p=100 r=100"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=5,height=3,framerate=30/1");

  const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> initialized{
      gst_harness_push_and_pull(
          harness.get(), gst_buffer_new_memdup(first.data(), first.size())),
      gst_buffer_unref};
  assert(gst_buffer_get_size(initialized.get()) == first.size());
  assert(gst_buffer_memcmp(initialized.get(), 0, first.data(), first.size()) ==
         0);

  const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> updated{
      gst_harness_push_and_pull(
          harness.get(), gst_buffer_new_memdup(second.data(), second.size())),
      gst_buffer_unref};
  assert(gst_buffer_get_size(updated.get()) == average.size());
  assert(gst_buffer_memcmp(updated.get(), 0, average.data(), average.size()) ==
         0);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
