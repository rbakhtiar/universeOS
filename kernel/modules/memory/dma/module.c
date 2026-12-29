#include "module.h"

const UniverseModuleDescriptor universe_module_memory_dma = {
    .id = "memory.dma",
    .name = "DMA-safe memory",
    .group = "Memory Management",
    .description = "Device-visible buffers, alignment constraints, and physical-address limits.",
    .module_path = "kernel/modules/memory/dma",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
