#include "module.h"

const UniverseModuleDescriptor universe_module_memory_cache = {
    .id = "memory.cache",
    .name = "Memory-object cache",
    .group = "Memory Management",
    .description = "Reusable typed caches for frequently allocated kernel objects.",
    .module_path = "kernel/modules/memory/cache",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
