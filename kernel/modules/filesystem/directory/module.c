#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_directory = {
    .id = "filesystem.directory",
    .name = "Directory operations",
    .group = "Filesystem Services",
    .description = "Creation and lookup of in-memory directory nodes.",
    .module_path = "kernel/modules/filesystem/directory",
    .implementation_path = "kernel/vfs.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
