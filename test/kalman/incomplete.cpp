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
//! @test Verifies a buffer smaller than its frame is an error, whether it holds
//! a part of the frame or nothing, and however large the frame is.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 7> part{0, 1, 2, 64, 127, 128, 254};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=2,framerate=30/1");

  assert(gst_harness_push(harness.get(),
                          gst_buffer_new_memdup(part.data(), part.size())) ==
         GST_FLOW_ERROR);
  assert(gst_harness_push(harness.get(), gst_buffer_new()) == GST_FLOW_ERROR);

  // The number of pixels of this frame does not fit in an `int`.
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=65536,height=65536,framerate=30/1");

  assert(gst_harness_push(harness.get(),
                          gst_buffer_new_memdup(part.data(), part.size())) ==
         GST_FLOW_ERROR);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
