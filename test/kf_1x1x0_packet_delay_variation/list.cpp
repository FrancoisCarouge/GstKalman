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
//! @test Verifies a list of packets passes through the element, the same one,
//! rather than packet by packet: the sinks of the network send a list faster.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};
  gst_harness_set_src_caps_str(harness.get(), "application/x-rtp");

  GstBufferList *passed{nullptr};
  gst_pad_add_probe(
      harness->sinkpad, GST_PAD_PROBE_TYPE_BUFFER_LIST,
      [](GstPad *pad, GstPadProbeInfo *info,
         gpointer data) -> GstPadProbeReturn {
        static_cast<void>(pad);
        *static_cast<GstBufferList **>(data) =
            gst_pad_probe_info_get_buffer_list(info);
        return GST_PAD_PROBE_OK;
      },
      static_cast<gpointer>(&passed), nullptr);

  auto *packets{gst_buffer_list_new()};
  for (int count{0}; count < 3; ++count) {
    gst_buffer_list_add(packets,
                        gst_buffer_new_allocate(nullptr, 1200, nullptr));
  }
  assert(gst_pad_push_list(harness->srcpad, packets) == GST_FLOW_OK);

  assert(passed == packets);
  assert(gst_harness_buffers_received(harness.get()) == 3);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
