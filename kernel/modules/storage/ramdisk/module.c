#include "module.h"

const UniverseModuleDescriptor universe_module_storage_ramdisk = {
    .id = "storage.ramdisk",
    .name = "RAM disk",
    .group = "Storage Devices",
    .description = "Block-device adapter backed by reserved memory.",
    .module_path = "kernel/modules/storage/ramdisk",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
