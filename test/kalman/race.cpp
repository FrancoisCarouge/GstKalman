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
#include <future>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies an application can set and read the properties while the
//! element filters: the thread sanitizer reports an access without the lock.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 8> frame{0, 64, 64, 128, 128, 200, 254, 255};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("kalman"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=2,framerate=30/1");

  // Each thread counts its own repetitions: repeating until the other is done
  // could starve it under Valgrind, which runs one thread at a time.
  constexpr int repetitions{500};
  const auto application{std::async(std::launch::async, [&harness] -> void {
    auto *object{G_OBJECT(harness->element)};

    for (int count{0}; count < repetitions; ++count) {
      gst_util_set_object_arg(object, "p", "100");
      gst_util_set_object_arg(object, "r", "100");

      GValue value{};
      g_object_get_property(object, "p", &value);
      assert(g_value_get_float(&value) == 100.F);
    }
  })};

  // The element reads the properties when it initializes its filters: at each
  // frame here, as each follows the start of a stream.
  for (int count{0}; count < repetitions; ++count) {
    assert(gst_harness_push_event(harness.get(),
                                  gst_event_new_stream_start("stream")));

    const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> filtered{
        gst_harness_push_and_pull(
            harness.get(), gst_buffer_new_memdup(frame.data(), frame.size())),
        gst_buffer_unref};
    assert(gst_buffer_memcmp(filtered.get(), 0, frame.data(), frame.size()) ==
           0);
  }

  application.wait();

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
