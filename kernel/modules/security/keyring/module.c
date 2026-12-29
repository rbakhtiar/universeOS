#include "module.h"

const UniverseModuleDescriptor universe_module_security_keyring = {
    .id = "security.keyring",
    .name = "Key management",
    .group = "Security",
    .description = "Kernel key storage and key lifecycle interfaces.",
    .module_path = "kernel/modules/security/keyring",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
