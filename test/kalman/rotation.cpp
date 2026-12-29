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
//! @test Verifies the filters restart from the first frame of a new resolution
//! of as many pixels, as that of a video which is rotated.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 32> landscape{
      0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
      16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
  constexpr std::array<guint8, 32> portrait{
      255, 254, 253, 252, 251, 250, 249, 248, 247, 246, 245,
      244, 243, 242, 241, 240, 239, 238, 237, 236, 235, 234,
      233, 232, 231, 230, 229, 228, 227, 226, 225, 224};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman p=100 r=100"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=8,height=4,framerate=30/1");

  const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> before{
      gst_harness_push_and_pull(
          harness.get(),
          gst_buffer_new_memdup(landscape.data(), landscape.size())),
      gst_buffer_unref};
  assert(gst_buffer_memcmp(before.get(), 0, landscape.data(),
                           landscape.size()) == 0);

  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=8,framerate=30/1");

  const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> after{
      gst_harness_push_and_pull(
          harness.get(),
          gst_buffer_new_memdup(portrait.data(), portrait.size())),
      gst_buffer_unref};
  assert(gst_buffer_memcmp(after.get(), 0, portrait.data(), portrait.size()) ==
         0);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
