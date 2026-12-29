#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_devfs = {
    .id = "filesystem.devfs",
    .name = "Device filesystem",
    .group = "Filesystem Services",
    .description = "Device-node view of the kernel device registry.",
    .module_path = "kernel/modules/filesystem/devfs",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
