#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_build = {
    .id = "tooling.build",
    .name = "Build system",
    .group = "Developer Tooling",
    .description = "Make-based freestanding build, ISO generation, and dependency checks.",
    .module_path = "kernel/modules/tooling/build",
    .implementation_path = "Makefile; scripts/build.sh",
    .state = UNIVERSE_MODULE_ACTIVE
};
