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

# Add a given run-time test.
#
# The test passes when its file compiles, links, and runs to completion: its
# verifications are assertions. It loads the plugin from the build tree, and no
# other, in its own process, with a registry of its own. The test is named after
# the directory it is declared in, and its file name:
# `gstkalman_<directory>_<name>_pass`. The `COMMAND` environment variable, read
# when configuring, is an optional command to run the test with, Valgrind for
# example.
#
# * NAME The name of the test file without extension.
function(pass NAME)
  get_filename_component(CALLER "${CMAKE_CURRENT_SOURCE_DIR}" NAME)

  set(TEST_TARGET "gstkalman_${CALLER}_${NAME}_pass")

  add_executable(${TEST_TARGET}_driver "${NAME}.cpp")
  add_dependencies(${TEST_TARGET}_driver gstkalman_library)
  target_link_libraries(
    ${TEST_TARGET}_driver
    PRIVATE
      gstkalman gstkalman_glib gstkalman_gobject gstkalman_gstreamer
      gstkalman_gstreamer_check gstkalman_main)
  separate_arguments(TEST_COMMAND UNIX_COMMAND "$ENV{COMMAND}")
  add_test(
    NAME ${TEST_TARGET}
    COMMAND ${TEST_COMMAND} $<TARGET_FILE:${TEST_TARGET}_driver>)
  set_tests_properties(
    ${TEST_TARGET}
    PROPERTIES
      ENVIRONMENT
      "GST_PLUGIN_PATH=$<TARGET_FILE_DIR:gstkalman_library>;GST_PLUGIN_SYSTEM_PATH_1_0=;GST_REGISTRY_FORK=no;GST_REGISTRY=${CMAKE_CURRENT_BINARY_DIR}/${TEST_TARGET}.bin"
  )
endfunction(pass)
