#include "module.h"

const UniverseModuleDescriptor universe_module_userland_services = {
    .id = "userland.services",
    .name = "Service manager",
    .group = "User Space",
    .description = "System service lifecycle and dependency ordering.",
    .module_path = "kernel/modules/userland/services",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
