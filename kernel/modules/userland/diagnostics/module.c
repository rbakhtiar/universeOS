#include "module.h"

const UniverseModuleDescriptor universe_module_userland_diagnostics = {
    .id = "userland.diagnostics",
    .name = "System diagnostics",
    .group = "User Space",
    .description = "Existing environment-check script and diagnostics tooling.",
    .module_path = "kernel/modules/userland/diagnostics",
    .implementation_path = "tools/doctor.sh",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
