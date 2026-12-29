#include "module.h"

const UniverseModuleDescriptor universe_module_userland_init = {
    .id = "userland.init",
    .name = "Init process",
    .group = "User Space",
    .description = "First user-space process and service launch policy.",
    .module_path = "kernel/modules/userland/init",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
