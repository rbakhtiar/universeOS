#include "module.h"

const UniverseModuleDescriptor universe_module_userland_shell = {
    .id = "userland.shell",
    .name = "Command shell",
    .group = "User Space",
    .description = "Existing command dispatch prototype; not yet wired into the booted desktop.",
    .module_path = "kernel/modules/userland/shell",
    .implementation_path = "shell/shell.cpp; shell/commands.lisp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
