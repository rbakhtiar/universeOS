#include "module.h"

const UniverseModuleDescriptor universe_module_storage_ahci = {
    .id = "storage.ahci",
    .name = "AHCI controller",
    .group = "Storage Devices",
    .description = "SATA host-controller discovery, command lists, and DMA.",
    .module_path = "kernel/modules/storage/ahci",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
