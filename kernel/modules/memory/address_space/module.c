#include "module.h"

const UniverseModuleDescriptor universe_module_memory_address_space = {
    .id = "memory.address_space",
    .name = "Address-space manager",
    .group = "Memory Management",
    .description = "Per-process page-table roots, user mappings, and address-space switching.",
    .module_path = "kernel/modules/memory/address_space",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
