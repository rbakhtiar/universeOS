#include "module.h"

const UniverseModuleDescriptor universe_module_memory_heap = {
    .id = "memory.heap",
    .name = "Kernel heap",
    .group = "Memory Management",
    .description = "Page-backed slab heap for small kernel allocations.",
    .module_path = "kernel/modules/memory/heap",
    .implementation_path = "kernel/heap.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
