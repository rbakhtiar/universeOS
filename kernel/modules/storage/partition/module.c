#include "module.h"

const UniverseModuleDescriptor universe_module_storage_partition = {
    .id = "storage.partition",
    .name = "Partition parser",
    .group = "Storage Devices",
    .description = "Partition table discovery and bounded partition metadata.",
    .module_path = "kernel/modules/storage/partition",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
