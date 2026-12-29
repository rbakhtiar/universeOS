#include "module.h"

const UniverseModuleDescriptor universe_module_security_random = {
    .id = "security.random",
    .name = "Entropy and random",
    .group = "Security",
    .description = "Hardware/software entropy collection and CSPRNG.",
    .module_path = "kernel/modules/security/random",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
