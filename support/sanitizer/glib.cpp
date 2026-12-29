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

//! @file
//! @brief Tells the thread sanitizer of the mutex of GLib.
//!
//! @details GLib implements its mutex by itself, in a library built without the
//! sanitizer, which then reports the accesses the mutex guards as races. An
//! executable linking this file has the plugin call these functions in place of
//! those of GLib, which they call.

#include <dlfcn.h>
#include <glib.h>
#include <sanitizer/tsan_interface.h>

#include <bit>
#include <cstdint>

namespace {
//! @brief Provides the function of GLib which one of this file stands for.
template <typename Function> auto original(const char *name) -> Function {
  return std::bit_cast<Function>(
      std::bit_cast<std::uintptr_t>(dlsym(RTLD_NEXT, name)));
}
} // namespace

void g_mutex_lock(GMutex *mutex) {
  static const auto lock{original<decltype(&g_mutex_lock)>("g_mutex_lock")};

  lock(mutex);
  __tsan_acquire(mutex);
}

void g_mutex_unlock(GMutex *mutex) {
  static const auto unlock{
      original<decltype(&g_mutex_unlock)>("g_mutex_unlock")};

  __tsan_release(mutex);
  unlock(mutex);
}
