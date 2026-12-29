#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_mount = {
    .id = "filesystem.mount",
    .name = "Mount table",
    .group = "Filesystem Services",
    .description = "Filesystem mount points and namespace attachment.",
    .module_path = "kernel/modules/filesystem/mount",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
