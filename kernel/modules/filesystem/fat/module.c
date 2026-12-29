#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_fat = {
    .id = "filesystem.fat",
    .name = "FAT filesystem",
    .group = "Filesystem Services",
    .description = "FAT volume parsing and persistent file access.",
    .module_path = "kernel/modules/filesystem/fat",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
