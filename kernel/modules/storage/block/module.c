#include "module.h"

const UniverseModuleDescriptor universe_module_storage_block = {
    .id = "storage.block",
    .name = "Block-device abstraction",
    .group = "Storage Devices",
    .description = "Sector-oriented read/write interface for persistent devices.",
    .module_path = "kernel/modules/storage/block",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
