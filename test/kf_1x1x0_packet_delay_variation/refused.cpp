/* GStreamer Kalman Filters Plugin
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
//! @test Verifies the properties keep their default values when the element is
//! created with values out of their ranges, which the framework refuses: no
//! uncertainty is negative, and that of the output is not below the least
//! jitter of the filter, 1 ms^2.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  g_test_expect_message("GLib-GObject", G_LOG_LEVEL_CRITICAL,
                        "*out of range for property 'p'*");
  g_test_expect_message("GLib-GObject", G_LOG_LEVEL_CRITICAL,
                        "*out of range for property 'q'*");
  g_test_expect_message("GLib-GObject", G_LOG_LEVEL_CRITICAL,
                        "*out of range for property 'r'*");
  const std::unique_ptr<GstElement, decltype(&gst_object_unref)> element{
      gst_parse_launch("rtpdelaytrend p=-1 q=-1 r=0.99", nullptr),
      gst_object_unref};
  g_test_assert_expected_messages();

  const auto read{[&element](const gchar *name) -> gdouble {
    GValue value{};
    g_object_get_property(G_OBJECT(element.get()), name, &value);
    return g_value_get_double(&value);
  }};

  assert(read("p") == 0.1);
  assert(read("q") == 0.001);
  assert(read("r") == 1.);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
