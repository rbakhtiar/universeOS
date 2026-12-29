#include "module.h"

const UniverseModuleDescriptor universe_module_storage_block = {
    .id = "storage.block",
    .name = "Block-device abstraction",
    .group = "Storage Devices",
    .description = "Validated sector-oriented block-device registry; physical drivers remain future work.",
    .module_path = "kernel/modules/storage/block",
    .implementation_path = "kernel/block.c",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
