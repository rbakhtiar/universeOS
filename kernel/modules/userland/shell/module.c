#include "module.h"

const UniverseModuleDescriptor universe_module_userland_shell = {
    .id = "userland.shell",
    .name = "Command shell",
    .group = "User Space",
    .description = "Built-in kernel-mode command shell with system information and RAM-filesystem commands; not yet isolated as a ring-3 user process.",
    .module_path = "kernel/modules/userland/shell",
    .implementation_path = "kernel/kernel.cpp; kernel/vfs.c; kernel/vfs.h",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
