#include "module.h"

const UniverseModuleDescriptor universe_module_memory_page_zero = {
    .id = "memory.page_zero",
    .name = "Zeroed physical pages",
    .group = "Memory Management",
    .description = "Physical page allocation through the HHDM with deterministic zero-fill.",
    .module_path = "kernel/modules/memory/page_zero",
    .implementation_path = "kernel/memory.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
