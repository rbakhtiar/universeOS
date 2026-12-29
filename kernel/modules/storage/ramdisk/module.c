#include "module.h"

const UniverseModuleDescriptor universe_module_storage_ramdisk = {
    .id = "storage.ramdisk",
    .name = "RAM disk",
    .group = "Storage Devices",
    .description = "Memory-backed read/write and read-only block-device driver.",
    .module_path = "kernel/modules/storage/ramdisk",
    .implementation_path = "kernel/ramdisk.c",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
