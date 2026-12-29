#include "module.h"

const UniverseModuleDescriptor universe_module_memory_swap = {
    .id = "memory.swap",
    .name = "Swap subsystem",
    .group = "Memory Management",
    .description = "Future backing-store policy for evicted anonymous memory pages.",
    .module_path = "kernel/modules/memory/swap",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
