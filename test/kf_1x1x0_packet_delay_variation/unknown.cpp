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

#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the element warns of a property identifier it does not know,
//! and changes neither its properties nor the value.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new("rtpdelaytrend"), gst_harness_teardown};

  constexpr guint unknown{99};
  auto *object{G_OBJECT(harness->element)};
  auto *klass{G_OBJECT_GET_CLASS(object)};
  auto *specification{g_object_class_find_property(klass, "p")};

  GValue value{};
  g_value_init(&value, G_TYPE_DOUBLE);
  g_value_set_double(&value, 100.);

  g_test_expect_message(nullptr, G_LOG_LEVEL_WARNING,
                        "*invalid property id 99*");
  klass->set_property(object, unknown, &value, specification);
  g_test_assert_expected_messages();

  g_test_expect_message(nullptr, G_LOG_LEVEL_WARNING,
                        "*invalid property id 99*");
  klass->get_property(object, unknown, &value, specification);
  g_test_assert_expected_messages();

  const double kept{g_value_get_double(&value)};
  assert(kept == 100.);
  assert(read(harness.get(), "p") == 0.1);
  assert(read(harness.get(), "q") == 0.001);
  assert(read(harness.get(), "r") == 1.);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
