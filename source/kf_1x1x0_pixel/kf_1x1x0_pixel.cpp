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
//! @brief The implementation of the element `kalman`.

#include "kf_1x1x0_pixel.hpp"

#include <fcarouge/kalman.hpp>
#include <glib-object.h>
#include <gst/base/gstbasetransform.h>
#include <gst/gst.h>

#include <algorithm>
#include <cstddef>
#include <execution>
#include <limits>
#include <memory>
#include <numeric>
#include <span>
#include <string_view>
#include <vector>

namespace {

//! @brief Releases a resource by the function of its C library.
template <auto Function> struct release {
  static void operator()(auto *resource) { Function(resource); }
};

using fcarouge::level;
using mp_units::si::second;

//! @brief The time elapsed between two frames.
using duration = mp_units::quantity<second, float>;

//! @brief The variance that the intensity of a pixel gains by unit of time.
using variance_rate =
    mp_units::quantity<pow<2>(fcarouge::pixel_intensity[level]) / second,
                       float>;

//! @brief The element `kalman`: it removes the noise of a raw video.
//!
//! @details Each value of a frame, a luma, a color, or a transparency, has a
//! Kalman filter of its own, kept from one frame to the next:
//!
//! @image html kf_1x1x0_pixel_layout.svg
//!
//! A filter measures its value, Z, and estimates what it is without the noise,
//! X. The properties of the element are variances, the squares of deviations in
//! levels of the values, from 0 to 255:
//!
//! - `p`, the estimate uncertainty, is how far the first frame may be from the
//!   picture without the noise.
//! - `q`, the process uncertainty, is how much a value may change in one
//!   second.
//! - `r`, the output uncertainty, is the noise of the video. It is 1/12 at
//!   least, the variance of the rounding of a value to a level.
//!
//! Without `q`, the default, a filter averages the frames: its estimate is
//! smooth, but late when the picture changes. With it, the estimate follows the
//! change, and keeps more of the noise:
//!
//! @image html kf_1x1x0_pixel.svg
//!
//! GStreamer draws the graph of any pipeline: its elements, their pads and
//! properties, and the capabilities between them. Here is that of
//! `videotestsrc ! kalman p=100 r=100 ! fakesink`:
//!
//! @image html kf_1x1x0_pixel_pipeline.svg
//!
//! @note The framework allocates the element as zeroed memory, without calling
//! its constructor nor its destructor: `gst_kalman_init` and
//! `gst_kalman_finalize` do so for the filters, and the former sets the
//! properties to their default values. The application sets the properties
//! while the stream runs: the object's lock guards them.
struct GstKalman {
  //! @brief The transform base class providing default support.
  GstBaseTransform element;

  //! @brief A Kalman filter for each value of the frame: the luma of a pixel,
  //! one of its colors, or its transparency.
  std::vector<fcarouge::pixel_filter> filters;

  //! @brief The width of the frame of the filters, in pixels.
  gint width;

  //! @brief The format of the frame of the filters, an interned string.
  const gchar *format;

  //! @brief The filter's initialization estimate uncertainty characteristics.
  float p;

  //! @brief The filter's initialization process uncertainty characteristics.
  float q;

  //! @brief The filter's initialization output uncertainty characteristics.
  float r;

  //! @brief The process uncertainty of the filters, by unit of time.
  variance_rate rate;

  //! @brief The timestamp of the last frame filtered, if it had one.
  GstClockTime timestamp;
};

//! @brief The identifiers of the GStreamer Kalman filter element properties.
//!
//! @details The framework reserves zero.
namespace property {
constexpr guint p{1};
constexpr guint q{2};
constexpr guint r{3};
} // namespace property

constexpr float default_p{1.F};
constexpr float default_q{0.F};
constexpr float default_r{1.F};

//! @brief The least output uncertainty: the variance of the rounding of a value
//! to a level. Without any, a filter certain of its estimate would divide zero
//! by zero.
constexpr float minimum_r{1.F / 12.F};

constexpr const gchar *name{"kalman"};
constexpr const gchar *classification{"Filter/Effect/Video"};
constexpr const gchar *long_name{"Kalman Filter"};
constexpr const gchar *description{
    "Filters the noise of a video, each pixel by its own Kalman filter."};
constexpr const gchar *author{"Francois Carouge <francois.carouge@gmail.com>"};

//! @brief The formats of the element: those which start by the luma of the
//! picture, on its own, of one byte per pixel, and those of three colors per
//! pixel, of one byte each, alone, with its transparency, or with an unused
//! byte.
constexpr const gchar *capabilities{
    "video/x-raw,format={GRAY8,I420,YV12,NV12,NV21,Y42B,Y444,"
    "RGB,BGR,RGBA,BGRA,ARGB,ABGR,RGBx,BGRx,xRGB,xBGR}"};

auto gst_kalman_get_type() -> GType;
void gst_kalman_class_init(gpointer klass, gpointer data);
void gst_kalman_init(GTypeInstance *instance, gpointer klass);
void gst_kalman_finalize(GObject *object);
void gst_kalman_set_property(GObject *object, guint prop_id,
                             const GValue *value, GParamSpec *pspec);
void gst_kalman_get_property(GObject *object, guint prop_id, GValue *value,
                             GParamSpec *pspec);
auto gst_kalman_stop(GstBaseTransform *base) -> gboolean;
auto gst_kalman_sink_event(GstBaseTransform *base, GstEvent *event) -> gboolean;
auto gst_kalman_transform_in_place(GstBaseTransform *base, GstBuffer *output)
    -> GstFlowReturn;

//! @brief Provides the type of the element.
//!
//! @details The first call registers the type in the framework: a final class
//! derived from the base transform element. The element adds nothing to the
//! class of its parent.
auto gst_kalman_get_type() -> GType {
  static const GType type{g_type_register_static_simple(
      GST_TYPE_BASE_TRANSFORM, "GstKalman", sizeof(GstBaseTransformClass),
      gst_kalman_class_init, sizeof(GstKalman), gst_kalman_init,
      G_TYPE_FLAG_FINAL)};

  return type;
}

//! @brief Provides the element of an instance.
//!
//! @details The framework warns when the instance is not of the element's type.
auto gst_kalman_cast(gpointer instance) -> GstKalman * {
  return G_TYPE_CHECK_INSTANCE_CAST(instance, gst_kalman_get_type(), GstKalman);
}

//! @brief Defines the element details.
//!
//! @details Sets up the element metadata, static sink and source, in-place
//! compute, and properties.
void gst_kalman_class_init(gpointer klass, gpointer data) {
  static_cast<void>(data);

  auto *object_klass{G_OBJECT_CLASS(klass)};
  object_klass->finalize = gst_kalman_finalize;
  object_klass->set_property = gst_kalman_set_property;
  object_klass->get_property = gst_kalman_get_property;

  constexpr GParamFlags described_readwrite{
      static_cast<GParamFlags>(static_cast<unsigned>(G_PARAM_READWRITE) |
                               static_cast<unsigned>(G_PARAM_STATIC_STRINGS))};
  constexpr auto max_float{std::numeric_limits<float>::max()};
  g_object_class_install_property(
      object_klass, property::p,
      g_param_spec_float("p", "P", "Initialize estimate uncertainty.", 0.,
                         max_float, default_p, described_readwrite));
  g_object_class_install_property(
      object_klass, property::q,
      g_param_spec_float("q", "Q",
                         "Initialize process uncertainty: the variance of the "
                         "change of a pixel in one second.",
                         0., max_float, default_q, described_readwrite));
  g_object_class_install_property(
      object_klass, property::r,
      g_param_spec_float("r", "R",
                         "Initialize output uncertainty: the variance of the "
                         "noise of a pixel, at least that of its rounding to a "
                         "level, 1/12.",
                         minimum_r, max_float, default_r, described_readwrite));

  auto *gstelement_klass{GST_ELEMENT_CLASS(klass)};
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

  auto *transform_klass{GST_BASE_TRANSFORM_CLASS(klass)};
  transform_klass->stop = GST_DEBUG_FUNCPTR(gst_kalman_stop);
  transform_klass->sink_event = GST_DEBUG_FUNCPTR(gst_kalman_sink_event);
  transform_klass->transform_ip =
      GST_DEBUG_FUNCPTR(gst_kalman_transform_in_place);
}

//! @brief Update the element instance data on property change.
void gst_kalman_set_property(GObject *object, guint prop_id,
                             const GValue *value, GParamSpec *pspec) {
  static_cast<void>(pspec);

  switch (auto *element{gst_kalman_cast(object)}; prop_id) {
  case property::p:
    GST_OBJECT_LOCK(object);
    element->p = g_value_get_float(value);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::q:
    GST_OBJECT_LOCK(object);
    element->q = g_value_get_float(value);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::r:
    GST_OBJECT_LOCK(object);
    element->r = g_value_get_float(value);
    GST_OBJECT_UNLOCK(object);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

//! @brief Provides the element instance data on property request.
void gst_kalman_get_property(GObject *object, guint prop_id, GValue *value,
                             GParamSpec *pspec) {
  static_cast<void>(pspec);

  switch (const auto *element{gst_kalman_cast(object)}; prop_id) {
  case property::p:
    GST_OBJECT_LOCK(object);
    g_value_set_float(value, element->p);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::q:
    GST_OBJECT_LOCK(object);
    g_value_set_float(value, element->q);
    GST_OBJECT_UNLOCK(object);
    break;
  case property::r:
    GST_OBJECT_LOCK(object);
    g_value_set_float(value, element->r);
    GST_OBJECT_UNLOCK(object);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

//! @brief Instantiates the element, its properties at their default values.
//!
//! @details The framework sets those which the application gives next, but for
//! a value out of its range, which leaves the default.
void gst_kalman_init(GTypeInstance *instance, gpointer klass) {
  static_cast<void>(klass);

  auto *element{gst_kalman_cast(instance)};
  std::construct_at(&element->filters);
  element->p = default_p;
  element->q = default_q;
  element->r = default_r;
}

//! @brief Destroys the element.
void gst_kalman_finalize(GObject *object) {
  std::destroy_at(&gst_kalman_cast(object)->filters);

  G_OBJECT_CLASS(g_type_class_peek(GST_TYPE_BASE_TRANSFORM))->finalize(object);
}

//! @brief Frees the filters when the stream stops, as the next one starts anew.
auto gst_kalman_stop(GstBaseTransform *base) -> gboolean {
  gst_kalman_cast(base)->filters = std::vector<fcarouge::pixel_filter>{};

  return TRUE;
}

//! @brief Clears the filters when the frames which follow do not continue those
//! before: after a flush, as a seek does, and when another stream starts.
auto gst_kalman_sink_event(GstBaseTransform *base, GstEvent *event)
    -> gboolean {
  // The framework serializes these events with the frames: no lock is needed.
  if (const auto type{GST_EVENT_TYPE(event)};
      type == GST_EVENT_FLUSH_STOP || type == GST_EVENT_STREAM_START) {
    gst_kalman_cast(base)->filters.clear();
  }

  return GST_BASE_TRANSFORM_CLASS(g_type_class_peek(GST_TYPE_BASE_TRANSFORM))
      ->sink_event(base, event);
}

//! @brief Provides the time elapsed between two frames, whichever comes first,
//! by their timestamps, or by the frame rate, if any, when either has none.
auto gst_kalman_elapsed(const GstStructure *data, GstClockTime previous,
                        GstClockTime current) -> duration {
  gint frames{0};
  gint seconds{1};
  gst_structure_get_fraction(data, "framerate", &frames, &seconds);
  GstClockTime elapsed{
      frames > 0 ? gst_util_uint64_scale_int(GST_SECOND, seconds, frames) : 0};

  if (GST_CLOCK_TIME_IS_VALID(previous) and GST_CLOCK_TIME_IS_VALID(current)) {
    elapsed = std::max(previous, current) - std::min(previous, current);
  }

  return static_cast<float>(elapsed) * mp_units::si::nano<second>;
}

//! @brief Filters the pixels of the frame in place, and initializes the filters
//! again on a change of resolution or format.
auto gst_kalman_transform_in_place(GstBaseTransform *element_base,
                                   GstBuffer *output) -> GstFlowReturn {

  const GstClockTime timestamp{GST_BUFFER_TIMESTAMP(output)};
  if (GST_CLOCK_TIME_IS_VALID(timestamp)) {
    gst_object_sync_values(GST_OBJECT(element_base), timestamp);
  }

  const std::unique_ptr<GstCaps, release<gst_caps_unref>> source_capabilities{
      gst_pad_get_current_caps(element_base->srcpad)};
  g_return_val_if_fail(source_capabilities.get(), GST_FLOW_ERROR);

  const auto *source_data{gst_caps_get_structure(source_capabilities.get(), 0)};
  g_return_val_if_fail(source_data, GST_FLOW_ERROR);

  gint width{0};
  g_return_val_if_fail(gst_structure_get_int(source_data, "width", &width),
                       GST_FLOW_ERROR);

  gint height{0};
  g_return_val_if_fail(gst_structure_get_int(source_data, "height", &height),
                       GST_FLOW_ERROR);

  const gchar *format{
      g_intern_string(gst_structure_get_string(source_data, "format"))};
  g_return_val_if_fail(format, GST_FLOW_ERROR);

  auto *element{gst_kalman_cast(element_base)};
  auto &filters{element->filters};

  // The framework does not verify that the frame has pixels.
  if (width <= 0 or height <= 0) {
    return GST_FLOW_ERROR;
  }

  // The values of a pixel are neighbors: its luma alone, or each letter of its
  // format, its three colors and its transparency.
  const std::string_view letters{format};
  const std::size_t depth{
      letters.contains("RGB") or letters.contains("BGR") ? letters.size() : 1};
  const std::size_t columns{static_cast<std::size_t>(width) * depth};
  const auto rows{static_cast<std::size_t>(height)};

  // The letter `x` of a format is a byte unused, the first or the last one of a
  // pixel: it has no filter.
  constexpr std::size_t colors{3};
  const bool unused{letters.contains('x')};
  const std::size_t offset{letters.starts_with('x') ? 1U : 0U};
  const std::size_t filtered{unused ? columns / depth * colors : columns};
  const std::size_t resolution{filtered * rows};

  // Each row is padded to a multiple of four bytes: the framework provides
  // other strides only to the elements which declare their support.
  constexpr std::size_t alignment{4};
  const std::size_t stride{(columns + alignment - 1) / alignment * alignment};

  GstMapInfo map;
  if (gst_buffer_map(output, &map, GST_MAP_READWRITE) == FALSE) {
    return GST_FLOW_ERROR;
  }
  const auto unmap{
      [&map](GstBuffer *buffer) -> void { gst_buffer_unmap(buffer, &map); }};
  const std::unique_ptr<GstBuffer, decltype(unmap)> mapping{output, unmap};

  // The framework does not verify that the buffer holds a complete frame.
  if (map.size < stride * rows) {
    return GST_FLOW_ERROR;
  }

  //! @todo Support additional formats, hardwares, contexts, and strategies.
  const std::span values{map.data, stride * rows};

  // The processors share the rows, as each one is too short to be shared.
  std::vector<std::size_t> indices(rows);
  std::ranges::iota(indices, std::size_t{0});
  const auto transform_pixels{[&](auto function) -> void {
    std::for_each(
        std::execution::par, std::begin(indices), std::end(indices),
        [&](std::size_t row) -> void {
          const auto pixels{values.subspan(row * stride, columns)};
          const auto estimators{
              std::span{filters}.subspan(row * filtered, filtered)};
          if (not unused) {
            std::transform(std::execution::unseq, std::begin(pixels),
                           std::end(pixels), std::begin(estimators),
                           std::begin(pixels), function);
            return;
          }
          for (std::size_t pixel{0}; pixel < filtered / colors; ++pixel) {
            const auto bytes{
                pixels.subspan((pixel * depth) + offset).first<colors>()};
            std::ranges::transform(
                bytes, estimators.subspan(pixel * colors).first<colors>(),
                std::begin(bytes), function);
          }
        });
  }};

  //! @todo Should this check be performed as an event, signal, or capabilities
  //! change instead of part of the transform?
  if (resolution != filters.size() or width != element->width or
      format != element->format) {
    element->width = width;
    element->format = format;

    GST_OBJECT_LOCK(element);
    const auto p{element->p * pow<2>(level)};
    element->rate = element->q * pow<2>(level) / second;
    const auto r{element->r * pow<2>(level)};
    GST_OBJECT_UNLOCK(element);

    //! @todo Support in-place non-default construction to avoid the secondary
    //! initialization loop?
    const fcarouge::pixel_filter initial{
        fcarouge::state{fcarouge::intensity{}},
        fcarouge::output<fcarouge::intensity>,
        fcarouge::estimate_uncertainty{p},
        fcarouge::process_uncertainty{fcarouge::intensity_variance{}},
        fcarouge::output_uncertainty{r}};
    filters.assign(resolution, initial);
    transform_pixels(
        []<typename Pixel>(const Pixel &pixel, auto &filter) -> Pixel {
          filter.x(static_cast<float>(pixel) * level);
          return pixel;
        });
  } else {
    const auto elapsed{
        gst_kalman_elapsed(source_data, element->timestamp, timestamp)};
    const fcarouge::intensity_variance q{element->rate * elapsed};
    transform_pixels([q]<typename Pixel>(const Pixel &pixel,
                                         auto &filter) -> Pixel {
      filter.q(q);
      filter.predict();
      filter.update(static_cast<float>(pixel) * level);
      using limit = std::numeric_limits<Pixel>;
      constexpr float minimum{limit::min()};
      constexpr float maximum{limit::max()};
      constexpr float half{0.5F};
      const float estimate{filter.x() / level};
      // In this order, an estimate which is not a number is the minimum.
      return static_cast<Pixel>(std::min(std::max(minimum, estimate), maximum) +
                                half);
    });
  }

  element->timestamp = timestamp;

  return GST_FLOW_OK;
}

} // namespace

// Defines the function which registers the element in the plugin.
GST_ELEMENT_REGISTER_DEFINE(kalman, name, GST_RANK_NONE, gst_kalman_get_type());
