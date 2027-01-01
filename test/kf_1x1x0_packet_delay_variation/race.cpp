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
#include <future>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies an application can set and read the properties while the
//! element takes them, at the first feedback of each stream: the thread
//! sanitizer reports an access without the lock.
//!
//! The feedback has one packet, and so no result to notify the application of:
//! the sanitizer does not know the lock with which GLib guards the
//! notifications of two threads.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  // Each thread counts its own repetitions: repeating until the other is done
  // could starve it under Valgrind, which runs one thread at a time.
  constexpr int repetitions{500};
  const auto application{std::async(std::launch::async, [&harness] -> void {
    for (int count{0}; count < repetitions; ++count) {
      gst_util_set_object_arg(G_OBJECT(harness->element), "p", "100");
      gst_util_set_object_arg(G_OBJECT(harness->element), "r", "100");
      assert(read(harness.get(), "p") == 100.);
      assert(read(harness.get(), "variation") == 0.);
    }
  })};

  for (int count{0}; count < repetitions; ++count) {
    gst_element_set_state(harness->element, GST_STATE_READY);
    gst_element_set_state(harness->element, GST_STATE_PLAYING);
    report(harness.get(), std::array{packet_times{.sent = GST_SECOND,
                                                  .received = GST_SECOND}});
  }

  application.wait();

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
