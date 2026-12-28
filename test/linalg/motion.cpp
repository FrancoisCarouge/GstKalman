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
#include <fcarouge/linalg.hpp>
#include <mp-units/systems/isq/space_and_time.h>

#include <cassert>
#include <tuple>

namespace fcarouge::test {
namespace {
using mp_units::one;
using mp_units::si::unit_symbols::m;
using mp_units::si::unit_symbols::m2;
using mp_units::si::unit_symbols::s;
using mp_units::si::unit_symbols::s2;

using duration = mp_units::quantity<s>;
using position = mp_units::quantity<mp_units::isq::length[m]>;
using velocity = mp_units::quantity<mp_units::isq::velocity[m / s]>;
using reciprocal_position = mp_units::quantity<one / mp_units::isq::length[m]>;
using reciprocal_velocity =
    mp_units::quantity<one / mp_units::isq::velocity[m / s]>;

using motion =
    typed_sparse_column_vector<double, sparse::dense<2, 1>, position, velocity>;
using reciprocal_motion = std::tuple<reciprocal_position, reciprocal_velocity>;
using motion_uncertainty =
    typed_sparse_matrix<double, sparse::dense<2, 2>, motion::row_indexes,
                        motion::row_indexes>;
using motion_noise =
    typed_sparse_matrix<double, sparse::diagonal<2>, motion::row_indexes,
                        motion::row_indexes>;
using motion_transition =
    typed_sparse_matrix<double, sparse::upper_triangular<2>,
                        motion::row_indexes, reciprocal_motion>;
using position_model =
    typed_sparse_matrix<double, sparse::pattern{sparse::shape<1, 2>, {{0, 0}}},
                        std::tuple<position>, reciprocal_motion>;

//! @brief A value of the type is what the velocity is multiplied by to give the
//! change of position.
template <typename Type>
concept elapsed = requires(motion_transition transition, Type value) {
  transition.at<0, 1>(value);
};

//! @test Verifies only the element of the right dimension is accepted, and the
//! structural zeros are not stored.
static_assert(elapsed<duration>);
static_assert(not elapsed<position>);
static_assert(not elapsed<double>);
static_assert(sizeof(motion_noise) == 2 * sizeof(double));
static_assert(sizeof(motion_transition) == 3 * sizeof(double));
static_assert(sizeof(position_model) == sizeof(double));

//! @test Verifies a filter of quantities stored in their sparsity patterns
//! estimates a velocity from a measured position, at values computed by hand.
[[maybe_unused]] const auto test{[] -> int {
  // Read when the test runs: the compiler otherwise runs the filter itself, and
  // leaves nothing to the sanitizers nor to the coverage.
  const volatile double measurement{4.};

  kalman filter{state{motion{0. * m, 0. * m / s}},
                output<position>,
                estimate_uncertainty{[] -> auto {
                  motion_uncertainty value;
                  value.at<0, 0>(1. * m2);
                  value.at<1, 1>(1. * m2 / s2);
                  return value;
                }()},
                process_uncertainty{[] -> auto {
                  motion_noise value;
                  value.at<0, 0>(1. * m2);
                  value.at<1, 1>(1. * m2 / s2);
                  return value;
                }()},
                output_uncertainty{1. * m2},
                output_model{[] -> auto {
                  position_model value;
                  value.at<0>(1. * one);
                  return value;
                }()},
                state_transition{[] -> auto {
                  motion_transition value;
                  value.at<0, 0>(1. * one);
                  value.at<0, 1>(1. * s);
                  value.at<1, 1>(1. * one);
                  return value;
                }()}};

  filter.predict();

  assert((filter.p().at<0, 0>() == 3. * m2));
  assert((filter.p().at<0, 1>() == 1. * m2 / s));
  assert((filter.p().at<1, 0>() == 1. * m2 / s));
  assert((filter.p().at<1, 1>() == 2. * m2 / s2));

  filter.update(position{measurement * m});

  assert(filter.x().at<0>() == 3. * m);
  assert(filter.x().at<1>() == 1. * m / s);
  assert((filter.p().at<0, 0>() == 0.75 * m2));
  assert((filter.p().at<0, 1>() == 0.25 * m2 / s));
  assert((filter.p().at<1, 0>() == 0.25 * m2 / s));
  assert((filter.p().at<1, 1>() == 1.75 * m2 / s2));

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
