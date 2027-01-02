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

#ifndef KF_1X1X0_PACKET_DELAY_VARIATION_HPP
#define KF_1X1X0_PACKET_DELAY_VARIATION_HPP

//! @file
//!
//! @brief The filter of the variation of the delay of the packets of a network.

#include <fcarouge/kalman.hpp>
#include <fcarouge/kalman_mp_units.hpp>
#include <mp-units/framework.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>

namespace fcarouge {
//! @brief The variation of the delay between two groups of packets: the time
//! between their arrivals, less the time between their departures.
//!
//! @details Positive when a queue grows on the path, negative when it empties.
//! A quantity kind of its own, never taken for a duration, though they share
//! their unit: they convert only explicitly.
inline constexpr struct delay_variation
    : mp_units::quantity_spec<mp_units::isq::time, mp_units::strict_kind> {
} delay_variation;

using mp_units::si::unit_symbols::ms;

using variation = mp_units::quantity<delay_variation[ms]>;
using variation_variance = mp_units::quantity<pow<2>(delay_variation[ms])>;

//! @brief The filter detecting the congestion of a network from the variation
//! of its delay.
//!
//! @par Credit
//! The arrival-time filter of the Google congestion control for real-time
//! communication, by Stefan Holmer, Henrik Lundin, Gaetano Carlucci, Luca De
//! Cicco, and Saverio Mascolo @cite holmer2016, sections 5.1 and 5.3, written
//! from its equations.
//!
//! @see https://datatracker.ietf.org/doc/html/draft-ietf-rmcat-gcc-02
//! @see @cite carlucci2016, the design and analysis of the congestion control,
//! https://doi.org/10.1145/2910017.2910605
//! @see
//! https://github.com/FrancoisCarouge/Kalman/tree/master/sample/kf_1x1x0_packet_delay_variation,
//! the sample of the same filter in Kalman.
//!
//! @details A video call sends an image every 33 ms, as a group of packets.
//! When a link of the network carries less than the call sends, the packets
//! wait in the queue of its router, each group longer than the one before. The
//! delay itself cannot be measured, because the clocks of the sender and the
//! receiver differ. Its variation can: the time between the arrivals of two
//! groups, less the time between their departures. The receiver sends the
//! arrival times back to the sender, where the filter runs:
//!
//! @image html kf_1x1x0_packet_delay_variation_layout.svg
//!
//! The state X is the variation of the delay [ms], constant but for its process
//! uncertainty: zero on a clear path, positive when a queue grows, negative
//! when it empties. A single measurement tells little: the jitter of the
//! network moves it about as much as the queue does.
//!
//! The jitter differs from one network to another, so the filter learns its
//! variance, the output uncertainty R [ms^2], from the innovation, between the
//! prediction and the update: an average of the squared innovations, the last
//! one weighing 1% at thirty groups per second. An innovation beyond three
//! deviations counts for three: a late group does not pass for jitter. The
//! limit holds for both signs, where the IETF draft names only the positive
//! one, as the variation that follows a late group is as negative.
//!
//! In the plotted run, the path is clear for ten seconds, but for a group 30 ms
//! late, which moves the estimate by 0.5 ms until the next group. Then the
//! queue grows by 3 ms with each group, for four seconds. The estimate exceeds
//! three of its standard deviations after 0.8 s, when the queue delays the
//! packets by 72 ms. It lags the variation, reaching 2.3 ms of the 3 ms: until
//! the estimate catches up, the filter also takes the change for jitter, and
//! its gain falls. Then the queue empties, and the estimate turns negative:
//!
//! @image html kf_1x1x0_packet_delay_variation.svg
using delay_variation_filter =
    decltype(kalman{state{variation{}}, output<variation>,
                    estimate_uncertainty{variation_variance{}},
                    process_uncertainty{variation_variance{}},
                    output_uncertainty{variation_variance{}}});

//! @brief The variance of the jitter, the output uncertainty R, learned from
//! the innovation: what the prediction missed is mostly jitter.
//!
//! @details The variance moves toward the squared innovation by 1% at thirty
//! groups per second, and more when they are further apart. An innovation
//! beyond three deviations counts for three, and the variance never falls below
//! 1 ms^2.
//!
//! @param previous The last variance of the jitter.
//! @param innovation The variation measured, less the one predicted.
//! @param interval The shortest time between the departures of two groups,
//! among the last ones.
//!
//! @see @cite holmer2016, section 5.3.
[[nodiscard]] auto jitter(variation_variance previous, variation innovation,
                          mp_units::quantity<mp_units::isq::time[ms]> interval)
    -> variation_variance;
} // namespace fcarouge

#endif // KF_1X1X0_PACKET_DELAY_VARIATION_HPP
