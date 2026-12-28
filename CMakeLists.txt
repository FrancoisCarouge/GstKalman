#[[ __          _      __  __          _   _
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

For more information, please refer to <https://unlicense.org> ]]

cmake_minimum_required(VERSION "4.5")

project(
  gstkalman
  DESCRIPTION "GStreamer Kalman Filter Video Plugin"
  HOMEPAGE_URL "https://github.com/FrancoisCarouge/GstKalman"
  LANGUAGES "CXX"
  VERSION "0.1.0")

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CPACK_PACKAGE_CHECKSUM "SHA512")
set(CPACK_PACKAGE_DESCRIPTION_FILE "${CMAKE_SOURCE_DIR}/README.md")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE.txt")
set(MP_UNITS_API_CONTRACTS "NONE")

include(CPack)
include(CTest)
include(FetchContent)
include(support/support.cmake)

cmake_pkg_config(IMPORT "gstreamer-1.0" REQUIRED)
cmake_pkg_config(IMPORT "gstreamer-base-1.0" REQUIRED)
cmake_pkg_config(IMPORT "gstreamer-check-1.0" REQUIRED)

find_package(PkgConfig REQUIRED)
find_package(TBB)

pkg_get_variable(GSTREAMER_PREFIX "gstreamer-1.0" "prefix")
pkg_get_variable(GSTREAMER_PLUGINS "gstreamer-1.0" "pluginsdir")
cmake_path(RELATIVE_PATH GSTREAMER_PLUGINS BASE_DIRECTORY "${GSTREAMER_PREFIX}")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE "${GSTREAMER_PREFIX}")
endif()

FetchContent_Declare(
  fcarouge-kalman
  GIT_REPOSITORY "https://github.com/FrancoisCarouge/Kalman"
  GIT_SHALLOW TRUE
  EXCLUDE_FROM_ALL
  SYSTEM)
FetchContent_Declare(
  fcarouge-sparse-linear-algebra
  GIT_REPOSITORY "https://github.com/FrancoisCarouge/SparseLinearAlgebra"
  GIT_SHALLOW TRUE
  EXCLUDE_FROM_ALL
  SYSTEM)
FetchContent_Declare(
  fcarouge-typed-linear-algebra
  GIT_REPOSITORY "https://github.com/FrancoisCarouge/TypedLinearAlgebra"
  GIT_SHALLOW TRUE
  EXCLUDE_FROM_ALL
  SYSTEM)
FetchContent_Declare(
  mp-units
  GIT_REPOSITORY "https://github.com/mpusz/mp-units"
  GIT_SHALLOW TRUE
  EXCLUDE_FROM_ALL
  SYSTEM
  SOURCE_SUBDIR "src")

FetchContent_MakeAvailable(fcarouge-kalman fcarouge-sparse-linear-algebra
                           fcarouge-typed-linear-algebra mp-units)

add_subdirectory("sample")
add_subdirectory("source")
add_subdirectory("support")
add_subdirectory("test")
