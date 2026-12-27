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
#include <gst/gst.h>

#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @test Verifies the element warns of a property identifier it does not know,
//! and changes neither its properties nor the value.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  constexpr guint unknown{99};
  const std::unique_ptr<GstElement, decltype(&gst_object_unref)> element{
      gst_element_factory_make("kalman", nullptr), gst_object_unref};
  auto *object{G_OBJECT(element.get())};
  auto *klass{G_OBJECT_GET_CLASS(object)};
  auto *specification{g_object_class_find_property(klass, "p")};

  GValue value{};
  g_value_init(&value, G_TYPE_FLOAT);
  g_value_set_float(&value, 100.F);

  g_test_expect_message(nullptr, G_LOG_LEVEL_WARNING,
                        "*invalid property id 99*");
  klass->set_property(object, unknown, &value, specification);
  g_test_assert_expected_messages();

  g_test_expect_message(nullptr, G_LOG_LEVEL_WARNING,
                        "*invalid property id 99*");
  klass->get_property(object, unknown, &value, specification);
  g_test_assert_expected_messages();

  assert(g_value_get_float(&value) == 100.F);

  g_object_get_property(object, "p", &value);
  assert(g_value_get_float(&value) == 1.F);

  g_object_get_property(object, "r", &value);
  assert(g_value_get_float(&value) == 1.F);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
