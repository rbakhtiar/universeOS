#include "module.h"

const UniverseModuleDescriptor universe_module_memory_physical = {
    .id = "memory.physical",
    .name = "Physical frame allocator",
    .group = "Memory Management",
    .description = "Bounded 4 KiB frame allocator populated from Limine usable regions.",
    .module_path = "kernel/modules/memory/physical",
    .implementation_path = "kernel/memory.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
