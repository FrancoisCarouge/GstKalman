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
//!
//! @brief The implementation of the filter of the variation of the delay of the
//! packets of a network.

#include "kf_1x1x0_packet_delay_variation.hpp"

#include <mp-units/framework.h>

#include <algorithm>
#include <cmath>

namespace fcarouge::packet_delay_variation {
auto jitter(variance previous, variation innovation, duration interval)
    -> variance {
  constexpr variance minimum{1. * pow<2>(delay_variation[ms])};
  constexpr duration period{1000. / 30. * ms};
  // The filter coefficient chi of the IETF draft, from its range of 0.001 to
  // 0.1.
  constexpr double weight{0.01};
  const double periods{interval / period};
  const double memory{std::pow(1. - weight, periods)};
  const variance square{
      std::min<variance>(innovation * innovation, 9. * previous)};
  return std::max<variance>((memory * previous) + ((1. - memory) * square),
                            minimum);
}
} // namespace fcarouge::packet_delay_variation
