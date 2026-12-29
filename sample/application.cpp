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
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string_view>

namespace fcarouge::sample {
namespace {

//! @brief Releases a resource by the function of its C library.
template <auto Function> struct release {
  static void operator()(auto *resource) { Function(resource); }
};

//! @brief Signal callback to link raw video pad to sink.
void link_pad_callback(GstElement *source, GstPad *pad, GstElement *sink);

//! @brief Bus watch callback to quit execution context on media stop.
auto quit_callback(auto bus, auto message, auto loop) -> gboolean;

//! @brief Pipeline cleanup scope deleter.
void gst_pipeline_destroy(GstElement *pipeline);

//! @brief Application example demonstrating usage of the Kalman element.
//!
//! @details Demonstrates a GStreamer application. Sets up a media pipeline.
//! Plays a file from a URI. Converts the media to raw video. Filters the frames
//! with a Kalman filter. Plays the video filtered video out. Also sets up a bus
//! watch and pad linking callbacks in support of the pipeline.
constexpr auto application{[](const gchar *uri) -> void {
  // Create a top-level bin media pipeline to manage media streaming.
  const std::unique_ptr<GstElement, release<gst_pipeline_destroy>> pipeline{
      gst_pipeline_new(nullptr)};
  assert(pipeline.get() && "Failed to create the pipeline.");

  // Create the execution context main loop where computation takes place.
  const std::unique_ptr<GMainLoop, release<g_main_loop_unref>> loop{
      g_main_loop_new(nullptr, 0)};
  assert(loop.get() && "Failed to create the event loop.");

  // Create a decoder bin element from URI to source the media.
  auto *const decoder{gst_element_factory_make("uridecodebin", nullptr)};
  assert(decoder && "Failed to create the decoder from URI element.");
  gst_util_set_object_arg(G_OBJECT(decoder), "uri", uri);

  // Create an element converting formats for compatibility.
  auto *const converter{gst_element_factory_make("videoconvert", nullptr)};
  assert(converter && "Failed to create the video conversion element.");

  // Create the Kalman filter element under demonstration.
  auto *const kalman{gst_element_factory_make("kalman", nullptr)};
  assert(kalman && "Failed to create the kalman filter element.");
  gst_util_set_object_arg(G_OBJECT(kalman), "p", "100");
  gst_util_set_object_arg(G_OBJECT(kalman), "r", "100");

  // Create an element to play the media out.
  auto *const sink{gst_element_factory_make("autovideosink", nullptr)};
  assert(sink && "Failed to create the video sink element.");

  // Add each element to the bin.
  for (auto &&element : {decoder, converter, kalman, sink}) {
    assert(gst_bin_add(GST_BIN(pipeline.get()), element));
  }

  // Chain the elements of the bin together, in order.
  assert(gst_element_link(converter, kalman));
  assert(gst_element_link(kalman, sink));

  // Attach a signal callback linking the pad to sink on pad addition.
  const gulong handler_id{g_signal_connect(
      decoder, "pad-added", G_CALLBACK(link_pad_callback), converter)};
  assert(handler_id != 0 && "Failed to connect the pad callback.");

  // Obtain the bus of the pipeline to instrument it.
  const std::unique_ptr<GstBus, release<gst_object_unref>> bus{
      gst_element_get_bus(pipeline.get())};
  assert(bus.get() && "Failed to obtain the pipeline bus.");

  // Watch the bus with a callback stopping the execution on error or media end.
  const guint watch_id{gst_bus_add_watch(bus.get(), quit_callback, loop.get())};
  assert(watch_id != 0 && "Failed to add the bus watch callback.");
  const std::unique_ptr<GstBus, release<gst_bus_remove_watch>> watch{bus.get()};

  // Prepare the pipeline to run.
  const GstStateChangeReturn state_changed{
      gst_element_set_state(pipeline.get(), GST_STATE_PLAYING)};
  assert(state_changed != GST_STATE_CHANGE_FAILURE &&
         "Failed to play the pipeline.");

  // Run! The loop will return on error or end of media.
  g_main_loop_run(loop.get());
}};

void link_pad_callback(GstElement *source, GstPad *pad, GstElement *sink) {
  static_cast<void>(source);

  // Obtain the media capabilities of the pad.
  const std::unique_ptr<GstCaps, release<gst_caps_unref>> pad_capabilities{
      gst_pad_get_current_caps(pad)};
  assert(pad_capabilities.get() && "Failed to obtain the pad's capabilities.");

  // Obtain the capabilities data.
  const auto *capabilities_data{
      gst_caps_get_structure(pad_capabilities.get(), 0)};
  assert(capabilities_data && "Failed to obtain the pad's capabilities data.");

  // View the name of the capabilities.
  const std::string_view capabilities_name{
      gst_structure_get_name(capabilities_data)};
  assert(!capabilities_name.empty() && "Failed to obtain the pad's type.");

  // Ignore all pads but the one offering raw video support.
  if (!capabilities_name.starts_with("video/x-raw")) {
    return;
  }

  // Obtain the existing pad of the sink element.
  const std::unique_ptr<GstPad, release<gst_object_unref>> sink_pad{
      gst_element_get_static_pad(sink, "sink")};
  assert(sink_pad.get() && "Failed to obtain the sink pad.");

  // Link the source and sink pads together.
  const GstPadLinkReturn link_status{gst_pad_link(pad, sink_pad.get())};
  assert(link_status == GST_PAD_LINK_OK && "Failed to link the sink pad.");
}

auto quit_callback(auto bus, auto message, auto loop) -> gboolean {
  static_cast<void>(bus);

  // Stop the execution context if the media ended or errored.
  if (const GstMessageType message_type{GST_MESSAGE_TYPE(message)};
      message_type == GST_MESSAGE_EOS || message_type == GST_MESSAGE_ERROR) {
    g_main_loop_quit(static_cast<GMainLoop *>(loop));
  }

  return true;
}

void gst_pipeline_destroy(GstElement *pipeline) {
  // Clean stop the pipeline before destrution.
  const GstStateChangeReturn state_changed{
      gst_element_set_state(pipeline, GST_STATE_NULL)};
  assert(state_changed != GST_STATE_CHANGE_FAILURE &&
         "Failed to clear the pipeline.");
  gst_object_unref(pipeline);
};

} // namespace
} // namespace fcarouge::sample

//! @brief Plays the media given as its argument, the path of a file or a URI.
auto main(int argc, char **argv) -> int {
  // Initialize the GStreamer library to enable framework usage, or terminate.
  gst_init(&argc, &argv);

  if (argc != 2) {
    std::cerr << "Usage: gstkalman_sample_application_driver <file or URI>\n";
    return EXIT_FAILURE;
  }

  const gchar *const media{argv[1]};
  const std::unique_ptr<gchar, fcarouge::sample::release<g_free>> uri{
      gst_uri_is_valid(media) == TRUE ? g_strdup(media)
                                      : gst_filename_to_uri(media, nullptr)};
  assert(uri.get() && "Failed to convert the path of the media to a URI.");

  fcarouge::sample::application(uri.get());

  return EXIT_SUCCESS;
}
