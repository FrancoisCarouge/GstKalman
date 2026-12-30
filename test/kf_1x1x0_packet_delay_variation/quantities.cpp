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

#include <kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.hpp>

#include <concepts>

namespace fcarouge::test {
namespace {
//! @brief A value of the type gives the filter an innovation, from which it
//! learns the jitter.
template <typename Type>
concept measurement =
    requires(packet_delay_variation::filter filter, Type value,
             packet_delay_variation::duration interval) {
      packet_delay_variation::jitter(filter.r(), value - filter.x(), interval);
      filter.update(value);
    };

//! @test Verifies the filter measures the variation of a delay only: neither a
//! duration, which becomes one explicitly, its variance, nor a number.
static_assert(measurement<packet_delay_variation::variation>);
static_assert(not measurement<packet_delay_variation::duration>);
static_assert(not measurement<packet_delay_variation::variance>);
static_assert(not measurement<double>);
static_assert(not std::convertible_to<packet_delay_variation::duration,
                                      packet_delay_variation::variation>);
static_assert(std::constructible_from<packet_delay_variation::variation,
                                      packet_delay_variation::duration>);
} // namespace
} // namespace fcarouge::test
