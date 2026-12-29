#include "module.h"

const UniverseModuleDescriptor universe_module_security_identity = {
    .id = "security.identity",
    .name = "User identity",
    .group = "Security",
    .description = "UID/GID model and identity lookup.",
    .module_path = "kernel/modules/security/identity",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
