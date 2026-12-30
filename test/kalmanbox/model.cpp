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

#include <fcarouge/kalman.hpp>
#include <kalmanbox/model.hpp>

#include <cassert>

namespace fcarouge::test {
namespace {
using box::column;
using box::height;
using box::horizontal;
using box::row;
using box::second;
using box::vertical;
using box::width;
using mp_units::one;

//! @test Verifies the filter moves a box by its velocities over the time
//! elapsed, then corrects both from the measured position and size, each axis
//! on its own, at values computed by hand.
[[maybe_unused]] const auto test{[] -> int {
  // Read when the test runs: the compiler otherwise runs the filter itself, and
  // leaves nothing to the sanitizers nor to the coverage.
  const volatile float measured{113.F};

  box::filter filter{
      state{box::state{
          100.F * horizontal[column], 50.F * vertical[row],
          20.F * width[column], 40.F * height[row],
          10.F * horizontal[column] / second, -20.F * vertical[row] / second,
          0.F * width[column] / second, 4.F * height[row] / second}},
      output<box::output>,
      estimate_uncertainty{[] -> auto {
        box::state_noise value;
        value.at<0, 0>(1.F * pow<2>(horizontal[column]));
        value.at<1, 1>(1.F * pow<2>(vertical[row]));
        value.at<2, 2>(1.F * pow<2>(width[column]));
        value.at<3, 3>(1.F * pow<2>(height[row]));
        value.at<4, 4>(1.F * pow<2>(horizontal[column] / second));
        value.at<5, 5>(1.F * pow<2>(vertical[row] / second));
        value.at<6, 6>(1.F * pow<2>(width[column] / second));
        value.at<7, 7>(1.F * pow<2>(height[row] / second));
        return value;
      }()},
      process_uncertainty{[] -> auto {
        box::state_noise value;
        value.at<0, 0>(0.75F * pow<2>(horizontal[column]));
        value.at<1, 1>(0.75F * pow<2>(vertical[row]));
        value.at<2, 2>(0.75F * pow<2>(width[column]));
        value.at<3, 3>(0.75F * pow<2>(height[row]));
        value.at<4, 4>(1.F * pow<2>(horizontal[column] / second));
        value.at<5, 5>(1.F * pow<2>(vertical[row] / second));
        value.at<6, 6>(1.F * pow<2>(width[column] / second));
        value.at<7, 7>(1.F * pow<2>(height[row] / second));
        return value;
      }()},
      output_uncertainty{[] -> auto {
        box::output_noise value;
        value.at<0, 0>(2.F * pow<2>(horizontal[column]));
        value.at<1, 1>(2.F * pow<2>(vertical[row]));
        value.at<2, 2>(2.F * pow<2>(width[column]));
        value.at<3, 3>(2.F * pow<2>(height[row]));
        return value;
      }()},
      output_model{[] -> auto {
        box::observation value;
        value.at<0, 0>(1.F * one);
        value.at<1, 1>(1.F * one);
        value.at<2, 2>(1.F * one);
        value.at<3, 3>(1.F * one);
        return value;
      }()},
      state_transition{[] -> auto {
        box::transition value;
        value.at<0, 0>(1.F * one);
        value.at<1, 1>(1.F * one);
        value.at<2, 2>(1.F * one);
        value.at<3, 3>(1.F * one);
        value.at<4, 4>(1.F * one);
        value.at<5, 5>(1.F * one);
        value.at<6, 6>(1.F * one);
        value.at<7, 7>(1.F * one);
        value.at<0, 4>(0.5F * second);
        value.at<1, 5>(0.5F * second);
        value.at<2, 6>(0.5F * second);
        value.at<3, 7>(0.5F * second);
        return value;
      }()}};

  filter.predict();

  assert(filter.x().at<0>() == 105.F * horizontal[column]);
  assert(filter.x().at<1>() == 40.F * vertical[row]);
  assert(filter.x().at<2>() == 20.F * width[column]);
  assert(filter.x().at<3>() == 42.F * height[row]);
  assert((filter.p().at<0, 0>() == 2.F * pow<2>(horizontal[column])));

  filter.update(box::output{measured * horizontal[column], 24.F * vertical[row],
                            28.F * width[column], 34.F * height[row]});

  assert(filter.x().at<0>() == 109.F * horizontal[column]);
  assert(filter.x().at<1>() == 32.F * vertical[row]);
  assert(filter.x().at<2>() == 24.F * width[column]);
  assert(filter.x().at<3>() == 38.F * height[row]);
  assert(filter.x().at<4>() == 11.F * horizontal[column] / second);
  assert(filter.x().at<5>() == -22.F * vertical[row] / second);
  assert(filter.x().at<6>() == 1.F * width[column] / second);
  assert(filter.x().at<7>() == 3.F * height[row] / second);
  assert((filter.p().at<3, 3>() == 1.F * pow<2>(height[row])));
  assert((filter.p().at<7, 7>() == 1.9375F * pow<2>(height[row] / second)));
  assert((filter.p().at<0, 2>() == 0.F * horizontal[column] * width[column]));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
