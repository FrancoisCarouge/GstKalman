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

//! @file
//! @brief The entry point and the metadata of the GStreamer Kalman filter video
//! plugin.

#include <gst/gst.h>

GST_ELEMENT_REGISTER_DECLARE(kalman);
GST_ELEMENT_REGISTER_DECLARE(rtpdelaytrend);

namespace {
constexpr const gchar *name{"kalman"};
constexpr const gchar *description{"A video Kalman filter plugin."};
constexpr const gchar *version{"0.1.0"};
constexpr const gchar *license{"Unlicense"};
constexpr const gchar *origin{"https://github.com/FrancoisCarouge/GstKalman"};

//! @brief Registers the elements of the plugin.
auto initialize(GstPlugin *plugin) -> gboolean {
  return static_cast<gboolean>(GST_ELEMENT_REGISTER(kalman, plugin) != FALSE and
                               GST_ELEMENT_REGISTER(rtpdelaytrend, plugin) !=
                                   FALSE);
}

// Defines and exports the entry point and metadata of the plugin.
GST_PLUGIN_DEFINE(GST_VERSION_MAJOR, GST_VERSION_MINOR, kalman, description,
                  initialize, version, license, name, origin)
} // namespace
