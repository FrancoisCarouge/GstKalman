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

//! @file
//! @brief The implementation of the element `rtpdelaytrend`, and of its filter.

#include "kf_1x1x0_packet_delay_variation.hpp"

#include <fcarouge/kalman.hpp>
#include <glib-object.h>
#include <gst/gst.h>
#include <mp-units/framework.h>
#include <mp-units/math.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <vector>

namespace fcarouge {
namespace {
//! @brief The time between two packets, or between two groups of packets.
using duration = mp_units::quantity<mp_units::isq::time[ms]>;
} // namespace

auto jitter(variation_variance previous, variation innovation,
            duration interval) -> variation_variance {
  constexpr variation_variance minimum{1. * pow<2>(delay_variation[ms])};
  constexpr duration period{1000. / 30. * ms};
  // The filter coefficient chi of the IETF draft, from its range of 0.001 to
  // 0.1.
  constexpr double weight{0.01};
  const double periods{interval / period};
  const double memory{std::pow(1. - weight, periods)};
  const variation_variance square{
      std::min<variation_variance>(innovation * innovation, 9. * previous)};
  return std::max<variation_variance>(
      (memory * previous) + ((1. - memory) * square), minimum);
}

namespace {
using mp_units::si::unit_symbols::ns;

//! @brief The origin of the clock of the sender.
constexpr struct sender_clock
    : mp_units::absolute_point_origin<mp_units::isq::time> {
} sender_clock;

//! @brief The origin of the clock of the receiver, unknown to the sender: the
//! times of the two clocks are never compared, only their durations.
constexpr struct receiver_clock
    : mp_units::absolute_point_origin<mp_units::isq::time> {
} receiver_clock;

// The clocks count nanoseconds in integers, as GStreamer does: a `double`, the
// default representation, rounds them beyond 104 days. The integers are signed,
// so that the difference of two times never wraps around.
using departure = mp_units::quantity_point<mp_units::isq::time[ns],
                                           sender_clock, std::int64_t>;
using arrival = mp_units::quantity_point<mp_units::isq::time[ns],
                                         receiver_clock, std::int64_t>;

//! @brief The times of a packet: when it left the sender, and when it reached
//! the receiver.
struct packet_times {
  departure sent;
  arrival received;
};

//! @brief Estimates the variation of the delay of a network from the times of
//! its packets.
//!
//! @details The packets sent together make a group, as those of an image. The
//! filter measures the time between the arrivals of two groups, less the time
//! between their departures: those of their last packets.
//!
//! @see @cite holmer2016, sections 5.1 to 5.3.
class estimator {
public:
  explicit estimator(const delay_variation_filter &initial) : filter{initial} {
    intervals.fill(duration::max());
  }

  //! @brief Takes the next packet received into account, and provides whether
  //! it completed a group, which updates the estimate.
  auto operator()(const packet_times &next) -> bool {
    // A packet received out of order is ignored.
    if (current and next.sent < current->last.sent) {
      return false;
    }

    // The clock of the receiver changed: no duration spans both.
    if (current and not continues(current->last, next)) {
      previous.reset();
      current.reset();
    }

    if (not current) {
      current = group{.first = next.sent, .last = next};
      return false;
    }

    if (joins(*current, next)) {
      current->last = next;
      return false;
    }

    const packet_times last{current->last};
    const bool measurable{previous.has_value()};
    if (measurable) {
      measure(*previous, last);
    }
    previous = last;
    current = group{.first = next.sent, .last = next};

    return measurable;
  }

  //! @brief The estimate of the variation of the delay.
  [[nodiscard]] auto estimate() const -> variation { return filter.x(); }

  //! @brief The deviation of the jitter.
  [[nodiscard]] auto jitter() const -> variation { return sqrt(filter.r()); }

private:
  //! @brief A group of packets: when its first one left, and its last one.
  struct group {
    departure first;
    packet_times last;
  };

  //! @brief Verifies the clock of the receiver is still the same: it did not go
  //! back, nor ahead by more than a second, as when another receiver takes
  //! over. An outage as long passes for a change: it is not measured either.
  [[nodiscard]] static auto continues(const packet_times &last,
                                      const packet_times &next) -> bool {
    constexpr duration limit{1000. * ms};
    const duration departing{next.sent - last.sent};
    const duration arriving{next.received - last.received};

    return arriving >= duration::zero() and arriving - departing <= limit;
  }

  //! @brief Verifies the packet belongs to a group: it left shortly after the
  //! first one, or it arrived shortly after the last one while it left longer
  //! after, as do the packets queued during an outage.
  [[nodiscard]] static auto joins(const group &joined, const packet_times &next)
      -> bool {
    constexpr duration burst{5. * ms};
    const duration departing{next.sent - joined.last.sent};
    const duration arriving{next.received - joined.last.received};

    return duration{next.sent - joined.first} <= burst or
           (arriving < burst and arriving < departing);
  }

  //! @brief Filters the variation of the delay between two groups.
  void measure(const packet_times &before, const packet_times &after) {
    const duration departing{after.sent - before.sent};
    const duration arriving{after.received - before.received};
    const variation measured{arriving - departing};

    intervals.at(count % intervals.size()) = departing;
    ++count;

    filter.predict();
    filter.r(fcarouge::jitter(filter.r(), measured - filter.x(),
                              std::ranges::min(intervals)));
    filter.update(measured);
  }

  delay_variation_filter filter;

  //! @brief The last packet of the group before the current one.
  std::optional<packet_times> previous;

  //! @brief The group which the next packets may join.
  std::optional<group> current;

  //! @brief The times between the departures of the last groups: those of one
  //! second, at thirty groups per second.
  std::array<duration, 30> intervals{};

  //! @brief The number of variations measured.
  std::size_t count{0};
};

//! @brief The element `rtpdelaytrend`: it estimates whether the delay of a
//! network grows, an early sign of its congestion.
//!
//! @details The element stands between the payloader and the session of the
//! sender of an RTP stream. The packets pass through it unchanged:
//!
//! @image html kf_1x1x0_packet_delay_variation_layout.svg
//!
//! The receiver returns the arrival times of the packets, as the transport-wide
//! congestion control extension of RTP provides. The session sends them
//! upstream in an event, `RTPTWCCPackets`, which the element reads and lets
//! through. The element groups the packets sent together, measures the
//! variation of the delay between two groups, Z, and estimates it without the
//! jitter, X. The application reads the results, or is notified of them:
//!
//! - `variation`, the estimate, in ms. Positive, a queue grows on the path;
//!   negative, it empties; about zero, it does neither: the path is clear, or
//!   the queue is full and the network loses packets.
//! - `jitter`, the deviation of the noise, in ms, learned from the network.
//!
//! The other properties are variances, in ms^2, which the filter takes at the
//! first feedback of a stream:
//!
//! - `p`, the estimate uncertainty, is how far from zero the variation may be
//!   at first.
//! - `q`, the process uncertainty, is how much the variation may change from
//!   one group of packets to the next: it is by group, whereas that of `kalman`
//!   is by second.
//! - `r`, the output uncertainty, is the jitter, until the filter learns it. It
//!   is 1 ms^2 at least.
//!
//! The filter takes a part of a severe congestion for jitter, and is then slow
//! to see its end: with the default properties, after four seconds at 70% more
//! than the network carries, the estimate takes about 17 s to return within 1
//! ms of zero. A greater `q` shortens it, and keeps more of the jitter.
//!
//! The application decides what to do of a congested network, to lower the
//! bitrate for example. Here is what the filter measures and estimates:
//!
//! @image html kf_1x1x0_packet_delay_variation.svg
//!
//! GStreamer draws the graph of any pipeline: its elements, their pads and
//! properties, and the capabilities between them. Here is that of
//! `audiotestsrc ! rtpL16pay ! rtpdelaytrend p=1 q=0.01 r=4 ! fakesink`,
//! without a session:
//!
//! @image html kf_1x1x0_packet_delay_variation_pipeline.svg
//!
//! @note The framework allocates the element as zeroed memory, without calling
//! its constructor nor its destructor. The thread of the feedback updates the
//! estimate while the application uses the properties: the object's lock guards
//! both.
struct GstRtpDelayTrend {
  //! @brief The element base class providing default support.
  GstElement element{};

  //! @brief The pad by which the packets leave, owned by the base class.
  GstPad *source{};

  //! @brief The filter's initialization estimate uncertainty characteristics.
  double p{};

  //! @brief The filter's initialization process uncertainty characteristics.
  double q{};

  //! @brief The filter's initialization output uncertainty characteristics.
  double r{};

  //! @brief The estimator, from the first feedback until the stream stops.
  std::optional<estimator> estimation;
};

// The element has nothing to destroy, and so no `finalize`.
static_assert(std::is_trivially_destructible_v<std::optional<estimator>>);

//! @brief The identifiers of the properties of the element.
//!
//! @details The framework reserves zero.
namespace property {
constexpr guint p{1};
constexpr guint q{2};
constexpr guint r{3};
constexpr guint variation{4};
constexpr guint jitter{5};
} // namespace property

constexpr double default_p{0.1};
constexpr double default_q{0.001};
constexpr double default_r{1.};

//! @brief The least output uncertainty, in ms^2: the filter never learns a
//! smaller jitter.
constexpr double minimum_r{1.};

//! @brief The unit of the results, which the properties give as numbers.
constexpr variation millisecond{1. * delay_variation[ms]};

constexpr const gchar *name{"rtpdelaytrend"};
constexpr const gchar *classification{"Filter/Network/RTP"};
constexpr const gchar *long_name{"RTP Delay Trend Estimator"};
constexpr const gchar *description{
    "Estimates whether the delay of a network grows, an early sign of its "
    "congestion, from the feedback of the receiver of an RTP stream."};
constexpr const gchar *author{"Francois Carouge <francois.carouge@gmail.com>"};
constexpr const gchar *capabilities{"application/x-rtp"};

auto gst_rtp_delay_trend_get_type() -> GType;
void gst_rtp_delay_trend_class_init(gpointer klass, gpointer data);
void gst_rtp_delay_trend_init(GTypeInstance *instance, gpointer klass);
void gst_rtp_delay_trend_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec);
void gst_rtp_delay_trend_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec);
auto gst_rtp_delay_trend_change_state(GstElement *base,
                                      GstStateChange transition)
    -> GstStateChangeReturn;
auto gst_rtp_delay_trend_chain(GstPad *pad, GstObject *parent,
                               GstBuffer *buffer) -> GstFlowReturn;
auto gst_rtp_delay_trend_chain_list(GstPad *pad, GstObject *parent,
                                    GstBufferList *list) -> GstFlowReturn;
auto gst_rtp_delay_trend_source_event(GstPad *pad, GstObject *parent,
                                      GstEvent *event) -> gboolean;

//! @brief Provides the type of the element.
//!
//! @details The first call registers the type in the framework: a final class
//! derived from that of the elements, to which it adds nothing.
auto gst_rtp_delay_trend_get_type() -> GType {
  static const GType type{g_type_register_static_simple(
      GST_TYPE_ELEMENT, "GstRtpDelayTrend", sizeof(GstElementClass),
      gst_rtp_delay_trend_class_init, sizeof(GstRtpDelayTrend),
      gst_rtp_delay_trend_init, G_TYPE_FLAG_FINAL)};

  return type;
}

//! @brief Provides the element of an instance.
//!
//! @details The framework warns when the instance is not of the element's type.
auto gst_rtp_delay_trend_cast(gpointer instance) -> GstRtpDelayTrend * {
  return G_TYPE_CHECK_INSTANCE_CAST(instance, gst_rtp_delay_trend_get_type(),
                                    GstRtpDelayTrend);
}

//! @brief Defines the element details: its metadata, pads, and properties.
void gst_rtp_delay_trend_class_init(gpointer klass, gpointer data) {
  static_cast<void>(data);

  auto *object_klass{G_OBJECT_CLASS(klass)};
  object_klass->set_property = gst_rtp_delay_trend_set_property;
  object_klass->get_property = gst_rtp_delay_trend_get_property;

  constexpr GParamFlags described_readwrite{
      static_cast<GParamFlags>(static_cast<unsigned>(G_PARAM_READWRITE) |
                               static_cast<unsigned>(G_PARAM_STATIC_STRINGS))};
  constexpr GParamFlags described_readable{
      static_cast<GParamFlags>(static_cast<unsigned>(G_PARAM_READABLE) |
                               static_cast<unsigned>(G_PARAM_STATIC_STRINGS))};
  constexpr auto max_double{std::numeric_limits<double>::max()};
  g_object_class_install_property(
      object_klass, property::p,
      g_param_spec_double("p", "P",
                          "Initialize estimate uncertainty: the variance of "
                          "the variation at first, in ms^2.",
                          0., max_double, default_p, described_readwrite));
  g_object_class_install_property(
      object_klass, property::q,
      g_param_spec_double("q", "Q",
                          "Initialize process uncertainty: the variance of the "
                          "change of the variation from one group of packets "
                          "to the next, in ms^2.",
                          0., max_double, default_q, described_readwrite));
  g_object_class_install_property(
      object_klass, property::r,
      g_param_spec_double("r", "R",
                          "Initialize output uncertainty: the variance of the "
                          "jitter until the filter learns it, in ms^2.",
                          minimum_r, max_double, default_r,
                          described_readwrite));
  g_object_class_install_property(
      object_klass, property::variation,
      g_param_spec_double("variation", "Variation",
                          "Estimate of the variation of the delay between two "
                          "groups of packets, in ms: positive when a queue "
                          "grows on the path, negative when it empties.",
                          -max_double, max_double, 0., described_readable));
  g_object_class_install_property(
      object_klass, property::jitter,
      g_param_spec_double("jitter", "Jitter",
                          "Deviation of the jitter of the network, in ms.", 0.,
                          max_double, 1., described_readable));

  auto *gstelement_klass{GST_ELEMENT_CLASS(klass)};
  gstelement_klass->change_state =
      GST_DEBUG_FUNCPTR(gst_rtp_delay_trend_change_state);
  gst_element_class_set_static_metadata(gstelement_klass, long_name,
                                        classification, description, author);

  GstStaticPadTemplate sink_template{
      .name_template = "sink",
      .direction = GstPadDirection::GST_PAD_SINK,
      .presence = GstPadPresence::GST_PAD_ALWAYS,
      .static_caps = GST_STATIC_CAPS(capabilities),
  };
  gst_element_class_add_pad_template(
      gstelement_klass, gst_static_pad_template_get(&sink_template));

  GstStaticPadTemplate source_template{
      .name_template = "src",
      .direction = GstPadDirection::GST_PAD_SRC,
      .presence = GstPadPresence::GST_PAD_ALWAYS,
      .static_caps = GST_STATIC_CAPS(capabilities),
  };
  gst_element_class_add_pad_template(
      gstelement_klass, gst_static_pad_template_get(&source_template));
}

//! @brief Instantiates the element and its pads, its properties at their
//! default values.
//!
//! @details The pads negotiate as if the element was not there. The framework
//! sets the properties which the application gives next, but for a value out of
//! its range, which leaves the default.
void gst_rtp_delay_trend_init(GTypeInstance *instance, gpointer klass) {
  auto *element{gst_rtp_delay_trend_cast(instance)};
  std::construct_at(&element->estimation);
  element->p = default_p;
  element->q = default_q;
  element->r = default_r;

  auto *gstelement_klass{GST_ELEMENT_CLASS(klass)};
  GstPad *sink{gst_pad_new_from_template(
      gst_element_class_get_pad_template(gstelement_klass, "sink"), "sink")};
  gst_pad_set_chain_function(sink, gst_rtp_delay_trend_chain);
  gst_pad_set_chain_list_function(sink, gst_rtp_delay_trend_chain_list);
  GST_PAD_SET_PROXY_CAPS(sink);
  GST_PAD_SET_PROXY_ALLOCATION(sink);
  gst_element_add_pad(&element->element, sink);

  element->source = gst_pad_new_from_template(
      gst_element_class_get_pad_template(gstelement_klass, "src"), "src");
  gst_pad_set_event_function(element->source, gst_rtp_delay_trend_source_event);
  GST_PAD_SET_PROXY_CAPS(element->source);
  gst_element_add_pad(&element->element, element->source);
}

//! @brief Update the element instance data on property change.
void gst_rtp_delay_trend_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec) {
  static_cast<void>(pspec);

  switch (auto *element{gst_rtp_delay_trend_cast(object)}; prop_id) {
  case property::p:
    GST_OBJECT_LOCK(object);
    element->p = g_value_get_double(value);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::q:
    GST_OBJECT_LOCK(object);
    element->q = g_value_get_double(value);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::r:
    GST_OBJECT_LOCK(object);
    element->r = g_value_get_double(value);
    GST_OBJECT_UNLOCK(object);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

//! @brief Provides the element instance data on property request.
void gst_rtp_delay_trend_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec) {
  static_cast<void>(pspec);

  switch (const auto *element{gst_rtp_delay_trend_cast(object)}; prop_id) {
  case property::p:
    GST_OBJECT_LOCK(object);
    g_value_set_double(value, element->p);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::q:
    GST_OBJECT_LOCK(object);
    g_value_set_double(value, element->q);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::r:
    GST_OBJECT_LOCK(object);
    g_value_set_double(value, element->r);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::variation:
    GST_OBJECT_LOCK(object);
    g_value_set_double(
        value, element->estimation
                   ? double{element->estimation->estimate() / millisecond}
                   : 0.);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::jitter:
    GST_OBJECT_LOCK(object);
    g_value_set_double(value,
                       element->estimation
                           ? double{element->estimation->jitter() / millisecond}
                           : std::sqrt(element->r));
    GST_OBJECT_UNLOCK(object);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

//! @brief Forgets the network when the stream stops, as the next one starts
//! anew.
auto gst_rtp_delay_trend_change_state(GstElement *base,
                                      GstStateChange transition)
    -> GstStateChangeReturn {
  const auto result{GST_ELEMENT_CLASS(g_type_class_peek(GST_TYPE_ELEMENT))
                        ->change_state(base, transition)};

  if (transition == GST_STATE_CHANGE_PAUSED_TO_READY) {
    GST_OBJECT_LOCK(base);
    gst_rtp_delay_trend_cast(base)->estimation.reset();
    GST_OBJECT_UNLOCK(base);
  }

  return result;
}

//! @brief Lets a packet through.
auto gst_rtp_delay_trend_chain(GstPad *pad, GstObject *parent,
                               GstBuffer *buffer) -> GstFlowReturn {
  static_cast<void>(pad);

  return gst_pad_push(gst_rtp_delay_trend_cast(parent)->source, buffer);
}

//! @brief Lets a list of packets through, whole: the sinks of the network send
//! a list faster than its packets one by one.
auto gst_rtp_delay_trend_chain_list(GstPad *pad, GstObject *parent,
                                    GstBufferList *list) -> GstFlowReturn {
  static_cast<void>(pad);

  return gst_pad_push_list(gst_rtp_delay_trend_cast(parent)->source, list);
}

//! @brief Provides the packets of the feedback which reached the receiver, in
//! the order of their arrival.
auto gst_rtp_delay_trend_received(const GstStructure *feedback)
    -> std::vector<packet_times> {
  // By its name: GLib deprecates the type of the array of the session.
  const GValue *value{gst_structure_get_value(feedback, "packets")};
  const auto *array{
      value != nullptr and G_VALUE_HOLDS(value, g_type_from_name("GValueArray"))
          ? static_cast<const GValueArray *>(g_value_get_boxed(value))
          : nullptr};
  if (array == nullptr) {
    return {};
  }

  std::vector<packet_times> packets;
  for (const GValue &item : std::span{array->values, array->n_values}) {
    // A packet lost has no arrival time.
    GstClockTime sent{GST_CLOCK_TIME_NONE};
    GstClockTime received{GST_CLOCK_TIME_NONE};
    const GstStructure *times{GST_VALUE_HOLDS_STRUCTURE(&item) != FALSE
                                  ? gst_value_get_structure(&item)
                                  : nullptr};
    if (times != nullptr) {
      gst_structure_get_clock_time(times, "local-ts", &sent);
      gst_structure_get_clock_time(times, "remote-ts", &received);
    }

    if (GST_CLOCK_TIME_IS_VALID(sent) and GST_CLOCK_TIME_IS_VALID(received)) {
      packets.push_back(
          {.sent = sender_clock + (static_cast<std::int64_t>(sent) * ns),
           .received =
               receiver_clock + (static_cast<std::int64_t>(received) * ns)});
    }
  }

  std::ranges::stable_sort(packets, {}, &packet_times::received);

  return packets;
}

//! @brief Estimates the variation of the delay from the feedback of the
//! receiver, and lets every event through.
auto gst_rtp_delay_trend_source_event(GstPad *pad, GstObject *parent,
                                      GstEvent *event) -> gboolean {
  if (gst_event_has_name(event, "RTPTWCCPackets") != FALSE) {
    const auto packets{
        gst_rtp_delay_trend_received(gst_event_get_structure(event))};
    auto *element{gst_rtp_delay_trend_cast(parent)};
    bool updated{false};

    GST_OBJECT_LOCK(element);
    if (not element->estimation) {
      constexpr auto square{pow<2>(delay_variation[ms])};
      element->estimation.emplace(delay_variation_filter{
          state{0. * delay_variation[ms]}, output<variation>,
          estimate_uncertainty{element->p * square},
          process_uncertainty{element->q * square},
          output_uncertainty{element->r * square}});
    }
    for (const packet_times &next : packets) {
      updated = (*element->estimation)(next) or updated;
    }
    GST_OBJECT_UNLOCK(element);

    if (updated) {
      g_object_notify(&parent->object, "variation");
      g_object_notify(&parent->object, "jitter");
    }
  }

  return gst_pad_event_default(pad, parent, event);
}

} // namespace

// Defines the function which registers the element in the plugin.
GST_ELEMENT_REGISTER_DEFINE(rtpdelaytrend, name, GST_RANK_NONE,
                            gst_rtp_delay_trend_get_type());
} // namespace fcarouge
