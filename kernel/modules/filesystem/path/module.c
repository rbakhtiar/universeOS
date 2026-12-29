#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_path = {
    .id = "filesystem.path",
    .name = "Path resolver",
    .group = "Filesystem Services",
    .description = "Absolute-path traversal and rejection of dot/dot-dot components.",
    .module_path = "kernel/modules/filesystem/path",
    .implementation_path = "kernel/vfs.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
