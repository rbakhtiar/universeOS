#include "module.h"

const UniverseModuleDescriptor universe_module_security_isolation = {
    .id = "security.isolation",
    .name = "Process isolation",
    .group = "Security",
    .description = "User/kernel separation and protected process address spaces.",
    .module_path = "kernel/modules/security/isolation",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
