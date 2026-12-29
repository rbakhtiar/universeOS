#include "module.h"

const UniverseModuleDescriptor universe_module_memory_virtual = {
    .id = "memory.virtual",
    .name = "Virtual memory mappings",
    .group = "Memory Management",
    .description = "Four-level x86-64 page-table map, unmap, and translation helpers.",
    .module_path = "kernel/modules/memory/virtual",
    .implementation_path = "kernel/vmm.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
