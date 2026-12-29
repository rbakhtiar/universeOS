#include "module.h"

const UniverseModuleDescriptor universe_module_storage_ramfs = {
    .id = "storage.ramfs",
    .name = "RAM filesystem",
    .group = "Storage Devices",
    .description = "Volatile filesystem with directories and page-backed files.",
    .module_path = "kernel/modules/storage/ramfs",
    .implementation_path = "kernel/vfs.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
