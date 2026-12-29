#include "module.h"

const UniverseModuleDescriptor universe_module_userland_login = {
    .id = "userland.login",
    .name = "Login manager",
    .group = "User Space",
    .description = "Authentication UI and session startup.",
    .module_path = "kernel/modules/userland/login",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
