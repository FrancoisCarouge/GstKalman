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

#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the element negotiates as if it was not there: it accepts the
//! RTP packets that the next element accepts, and announces those it receives.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  const auto accepts{[&harness](const gchar *description) -> bool {
    const std::unique_ptr<GstCaps, decltype(&gst_caps_unref)> capabilities{
        gst_caps_from_string(description), gst_caps_unref};
    return gst_pad_peer_query_accept_caps(harness->srcpad,
                                          capabilities.get()) != FALSE;
  }};

  assert(accepts("application/x-rtp,payload=96"));
  assert(accepts("application/x-rtp,payload=97"));
  assert(not accepts("application/x-rtcp"));

  gst_harness_set_caps_str(harness.get(), "application/x-rtp,payload=96",
                           "application/x-rtp,payload=96");

  assert(accepts("application/x-rtp,payload=96"));
  assert(not accepts("application/x-rtp,payload=97"));

  const std::unique_ptr<GstCaps, decltype(&gst_caps_unref)> sent{
      gst_pad_get_current_caps(harness->srcpad), gst_caps_unref};
  const std::unique_ptr<GstCaps, decltype(&gst_caps_unref)> received{
      gst_pad_get_current_caps(harness->sinkpad), gst_caps_unref};
  assert(gst_caps_is_equal(sent.get(), received.get()) != FALSE);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
