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
#include <string>

namespace fcarouge::test {
namespace {
//! @test Verifies the element filters the luma of each of its formats, and
//! leaves the colors unchanged.
[[maybe_unused]] const auto filtered{[] -> int {
  gst_init(nullptr, nullptr);

  // The luma, then the colors, in as many bytes as the largest format.
  constexpr std::array<guint8, 24> first{0, 64, 64, 128, 128, 200, 254, 255,
                                         0, 1,  2,  3,   4,   5,   6,   7,
                                         8, 9,  10, 11,  12,  13,  14,  15};
  constexpr std::array<guint8, 24> second{
      64,  0,   128, 64,  128, 100, 0,   255, 240, 241, 242, 243,
      244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255};
  constexpr std::array<guint8, 24> average{
      32,  32,  96,  96,  128, 150, 127, 255, 240, 241, 242, 243,
      244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255};

  for (const std::string format :
       {"GRAY8", "I420", "YV12", "NV12", "NV21", "Y42B", "Y444"}) {
    const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
        gst_harness_new_parse("kalman p=100 r=100"), gst_harness_teardown};
    gst_harness_set_src_caps_str(
        harness.get(),
        ("video/x-raw,format=" + format + ",width=4,height=2,framerate=30/1")
            .c_str());

    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> initialized{
        gst_harness_push_and_pull(
            harness.get(), gst_buffer_new_memdup(first.data(), first.size())),
        gst_buffer_unref};
    assert(gst_buffer_memcmp(initialized.get(), 0, first.data(),
                             first.size()) == 0);

    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> updated{
        gst_harness_push_and_pull(
            harness.get(), gst_buffer_new_memdup(second.data(), second.size())),
        gst_buffer_unref};
    assert(gst_buffer_memcmp(updated.get(), 0, average.data(),
                             average.size()) == 0);
  }

  return 0;
}()};

//! @test Verifies the element refuses the formats it would damage: packed
//! colors, more than one byte per value, and tiles.
[[maybe_unused]] const auto refused{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman"), gst_harness_teardown};

  for (const std::string format : {"RGB", "BGRx", "YUY2", "GRAY16_LE",
                                   "I420_10LE", "P010_10LE", "NV12_64Z32"}) {
    const std::unique_ptr<GstCaps, decltype(&gst_caps_unref)> capabilities{
        gst_caps_from_string(("video/x-raw,format=" + format +
                              ",width=4,height=2,framerate=30/1")
                                 .c_str()),
        gst_caps_unref};
    assert(gst_pad_peer_query_accept_caps(harness->srcpad,
                                          capabilities.get()) == FALSE);
  }

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
