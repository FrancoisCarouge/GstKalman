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

#ifndef KF_1X1X0_PACKET_DELAY_VARIATION_FEEDBACK_HPP
#define KF_1X1X0_PACKET_DELAY_VARIATION_FEEDBACK_HPP

//! @file
//! @brief The feedback of the receiver of an RTP stream, for the tests.

#include <glib-object.h>
#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <algorithm>
#include <format>
#include <span>
#include <string>
#include <vector>

namespace fcarouge::test {
//! @brief When a packet left the sender, then reached the receiver, each by its
//! own clock. A packet lost has no arrival time.
struct packet_times {
  GstClockTime sent{GST_CLOCK_TIME_NONE};
  GstClockTime received{GST_CLOCK_TIME_NONE};
};

//! @brief Sends the feedback upstream to the element, as the RTP session of the
//! sender does.
inline void report(GstHarness *harness, std::span<GValue> packets) {
  const GValueArray array{.n_values = static_cast<guint>(packets.size()),
                          .values = packets.data(),
                          .n_prealloced = 0};
  GValue field{};
  g_value_init(&field, g_type_from_name("GValueArray"));
  g_value_set_boxed(&field, &array);

  auto *structure{gst_structure_new_empty("RTPTWCCPackets")};
  gst_structure_take_value(structure, "packets", &field);
  gst_harness_push_upstream_event(
      harness, gst_event_new_custom(GST_EVENT_CUSTOM_UPSTREAM, structure));
}

//! @brief Sends the feedback of the packets upstream to the element.
inline void report(GstHarness *harness, std::span<const packet_times> packets) {
  std::vector<GValue> values;
  for (const packet_times &packet : packets) {
    const std::string description{std::format(
        "RTPTWCCPacket, local-ts=(guint64){}, "
        "remote-ts=(guint64){}, lost=(boolean){};",
        packet.sent, packet.received, packet.received == GST_CLOCK_TIME_NONE)};
    GValue value{};
    g_value_init(&value, GST_TYPE_STRUCTURE);
    g_value_take_boxed(&value,
                       gst_structure_new_from_string(description.c_str()));
    values.push_back(value);
  }

  report(harness, values);
  std::ranges::for_each(values,
                        [](GValue &value) -> void { g_value_unset(&value); });
}

//! @brief Reads a property of the element.
[[nodiscard]] inline auto read(const GstHarness *harness, const gchar *property)
    -> double {
  GValue value{};
  g_object_get_property(&harness->element->object.object, property, &value);

  return g_value_get_double(&value);
}
} // namespace fcarouge::test

#endif // KF_1X1X0_PACKET_DELAY_VARIATION_FEEDBACK_HPP
