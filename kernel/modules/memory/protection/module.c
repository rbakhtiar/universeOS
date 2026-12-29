#include "module.h"

const UniverseModuleDescriptor universe_module_memory_protection = {
    .id = "memory.protection",
    .name = "Memory protection",
    .group = "Memory Management",
    .description = "W^X policy, guard pages, kernel/user access policy, and page permissions.",
    .module_path = "kernel/modules/memory/protection",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
