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
#include <gst/check/gstharness.h>
#include <gst/gst.h>

#include <cassert>
#include <memory>

namespace fcarouge::test {
namespace {
//! @brief Provides a memory without any data.
auto allocate(GstAllocator *allocator, gsize size, GstAllocationParams *params)
    -> GstMemory * {
  auto memory{std::make_unique<GstMemory>()};
  gst_memory_init(memory.get(), params->flags, allocator, nullptr, size,
                  params->align, 0, size);

  return memory.release();
}

//! @brief Frees a memory.
void deallocate(GstAllocator *allocator, GstMemory *memory) {
  static_cast<void>(allocator);

  std::default_delete<GstMemory>{}(memory);
}

//! @brief Fails to map a memory.
auto map(GstMemory *memory, gsize size, GstMapFlags flags) -> gpointer {
  static_cast<void>(memory);
  static_cast<void>(size);
  static_cast<void>(flags);

  return nullptr;
}

//! @brief Fails to copy a memory.
auto copy(GstMemory *memory, gssize offset, gssize size) -> GstMemory * {
  static_cast<void>(memory);
  static_cast<void>(offset);
  static_cast<void>(size);

  return nullptr;
}

//! @brief Defines the allocation of the unmappable memory.
void initialize_class(gpointer klass, gpointer data) {
  static_cast<void>(data);

  auto *allocator_klass{GST_ALLOCATOR_CLASS(klass)};
  allocator_klass->alloc = allocate;
  allocator_klass->free = deallocate;
}

//! @brief Defines the access to the unmappable memory.
void initialize_instance(GTypeInstance *instance, gpointer klass) {
  static_cast<void>(klass);

  auto *allocator{GST_ALLOCATOR(instance)};
  allocator->mem_type = "unmappable";
  allocator->mem_map = map;
  allocator->mem_copy = copy;
}

//! @test Verifies a buffer whose memory cannot be mapped is an error, as that
//! of a device may be.
[[maybe_unused]] const auto test{[] -> int {
  gst_init(nullptr, nullptr);

  const std::unique_ptr<GstAllocator, decltype(&gst_object_unref)> allocator{
      GST_ALLOCATOR(g_object_new_with_properties(
          g_type_register_static_simple(GST_TYPE_ALLOCATOR, "Unmappable",
                                        sizeof(GstAllocatorClass),
                                        initialize_class, sizeof(GstAllocator),
                                        initialize_instance, G_TYPE_FLAG_NONE),
          0, nullptr, nullptr)),
      gst_object_unref};
  const std::unique_ptr<GstHarness, decltype(&gst_harness_teardown)> harness{
      gst_harness_new_parse("kalman"), gst_harness_teardown};
  gst_harness_set_src_caps_str(
      harness.get(),
      "video/x-raw,format=GRAY8,width=4,height=2,framerate=30/1");

  assert(gst_harness_push(harness.get(),
                          gst_buffer_new_allocate(allocator.get(), 8,
                                                  nullptr)) == GST_FLOW_ERROR);

  return 0;
}()};
} // namespace
} // namespace fcarouge::test
