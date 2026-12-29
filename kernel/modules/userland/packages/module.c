#include "module.h"

const UniverseModuleDescriptor universe_module_userland_packages = {
    .id = "userland.packages",
    .name = "Package manager",
    .group = "User Space",
    .description = "Package install/update/remove workflows and dependency checks.",
    .module_path = "kernel/modules/userland/packages",
    .implementation_path = "tools/packages.java",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
