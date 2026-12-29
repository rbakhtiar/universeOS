#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_permissions = {
    .id = "filesystem.permissions",
    .name = "Filesystem permissions",
    .group = "Filesystem Services",
    .description = "Ownership, mode bits, access checks, and metadata validation.",
    .module_path = "kernel/modules/filesystem/permissions",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
