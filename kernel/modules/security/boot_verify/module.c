#include "module.h"

const UniverseModuleDescriptor universe_module_security_boot_verify = {
    .id = "security.boot_verify",
    .name = "Verified boot",
    .group = "Security",
    .description = "Boot-chain verification and trusted image policy.",
    .module_path = "kernel/modules/security/boot_verify",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
