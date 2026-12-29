#include "module.h"

const UniverseModuleDescriptor universe_module_memory_slab = {
    .id = "memory.slab",
    .name = "Slab allocation classes",
    .group = "Memory Management",
    .description = "Small-object size classes used by the current early kernel heap.",
    .module_path = "kernel/modules/memory/slab",
    .implementation_path = "kernel/heap.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
