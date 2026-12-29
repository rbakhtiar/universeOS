#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_file_io = {
    .id = "filesystem.file_io",
    .name = "File read/write",
    .group = "Filesystem Services",
    .description = "Offset-based file reads and writes spanning physical pages.",
    .module_path = "kernel/modules/filesystem/file_io",
    .implementation_path = "kernel/vfs.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
