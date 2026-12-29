#include "module.h"

const UniverseModuleDescriptor universe_module_userland_settings = {
    .id = "userland.settings",
    .name = "System settings",
    .group = "User Space",
    .description = "Existing settings utility prototype for configuration management.",
    .module_path = "kernel/modules/userland/settings",
    .implementation_path = "tools/UniverseSettings/Program.cs",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
