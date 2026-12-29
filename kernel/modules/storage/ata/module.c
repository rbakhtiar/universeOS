#include "module.h"

const UniverseModuleDescriptor universe_module_storage_ata = {
    .id = "storage.ata",
    .name = "ATA device driver",
    .group = "Storage Devices",
    .description = "Legacy ATA PIO probing and block I/O.",
    .module_path = "kernel/modules/storage/ata",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
