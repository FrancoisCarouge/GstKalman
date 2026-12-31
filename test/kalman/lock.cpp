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

#include <glib-object.h>
#include <gst/base/gstbasetransform.h>
#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <array>
#include <cassert>
#include <chrono>
#include <future>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the element holds its lock to write a property, to read one,
//! and to initialize its filters from them: none completes while another thread
//! holds the lock, all do once it is released.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr std::array<guint8, 8> frame{0, 64, 64, 128, 128, 200, 254, 255};

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("kalman"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=2,framerate=30/1");

  const std::unique_ptr<GstBuffer, decltype(&gst_buffer_unref)> buffer{
      gst_buffer_new_memdup(frame.data(), frame.size()), gst_buffer_unref};
  auto *object{G_OBJECT(harness->element)};
  const auto *klass{static_cast<const GstBaseTransformClass *>(
      g_type_class_peek(G_OBJECT_TYPE(object)))};

  // The framework also takes the lock, to notify of a property and to push a
  // buffer: the test defers the former, and calls the element for the latter.
  g_object_freeze_notify(object);
  GST_OBJECT_LOCK(object);

  auto written{std::async(std::launch::async, [object] -> void {
    gst_util_set_object_arg(object, "p", "100");
  })};
  auto read{std::async(std::launch::async, [object] -> gfloat {
    GValue value{};
    g_object_get_property(object, "r", &value);
    return g_value_get_float(&value);
  })};
  auto filtered{
      std::async(std::launch::async, [object, klass, &buffer] -> auto {
        return klass->transform_ip(GST_BASE_TRANSFORM_CAST(object),
                                   buffer.get());
      })};

  const auto deadline{std::chrono::steady_clock::now() +
                      std::chrono::milliseconds{100}};
  assert(written.wait_until(deadline) == std::future_status::timeout);
  assert(read.wait_until(deadline) == std::future_status::timeout);
  assert(filtered.wait_until(deadline) == std::future_status::timeout);

  GST_OBJECT_UNLOCK(object);

  // The thread sanitizer does not see the lock of GLib: wait for the thread
  // which queued a notification before releasing it.
  written.get();
  g_object_thaw_notify(object);

  assert(read.get() == 1.F);
  assert(filtered.get() == GST_FLOW_OK);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
