#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_documentation = {
    .id = "tooling.documentation",
    .name = "Developer documentation",
    .group = "Developer Tooling",
    .description = "Build, architecture, limitation, and subsystem documentation.",
    .module_path = "kernel/modules/tooling/documentation",
    .implementation_path = "docs/",
    .state = UNIVERSE_MODULE_ACTIVE
};
