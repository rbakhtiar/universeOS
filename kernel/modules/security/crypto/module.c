#include "module.h"

const UniverseModuleDescriptor universe_module_security_crypto = {
    .id = "security.crypto",
    .name = "Cryptographic primitives",
    .group = "Security",
    .description = "Audited cryptographic primitives and constant-time helpers.",
    .module_path = "kernel/modules/security/crypto",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
