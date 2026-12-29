#include "module.h"

const UniverseModuleDescriptor universe_module_storage_flush = {
    .id = "storage.flush",
    .name = "Storage flush and barriers",
    .group = "Storage Devices",
    .description = "Durability ordering and device flush semantics.",
    .module_path = "kernel/modules/storage/flush",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
