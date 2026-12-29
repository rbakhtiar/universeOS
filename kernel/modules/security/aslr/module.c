#include "module.h"

const UniverseModuleDescriptor universe_module_security_aslr = {
    .id = "security.aslr",
    .name = "Address randomization",
    .group = "Security",
    .description = "Randomized user address-space layout.",
    .module_path = "kernel/modules/security/aslr",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
