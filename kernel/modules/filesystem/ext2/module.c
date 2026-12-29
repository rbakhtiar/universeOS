#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_ext2 = {
    .id = "filesystem.ext2",
    .name = "Ext2 filesystem",
    .group = "Filesystem Services",
    .description = "Read/write support for a simple journaling-free disk filesystem.",
    .module_path = "kernel/modules/filesystem/ext2",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
