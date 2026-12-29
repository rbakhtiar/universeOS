#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_initramfs = {
    .id = "filesystem.initramfs",
    .name = "Initramfs loader",
    .group = "Filesystem Services",
    .description = "Boot-time archive parsing and initial userland files.",
    .module_path = "kernel/modules/filesystem/initramfs",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
