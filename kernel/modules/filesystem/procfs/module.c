#include "module.h"

const UniverseModuleDescriptor universe_module_filesystem_procfs = {
    .id = "filesystem.procfs",
    .name = "Process filesystem",
    .group = "Filesystem Services",
    .description = "Introspection view for tasks, memory, and kernel statistics.",
    .module_path = "kernel/modules/filesystem/procfs",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
