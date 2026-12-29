#include "module.h"

const UniverseModuleDescriptor universe_module_security_capability = {
    .id = "security.capability",
    .name = "Capability checks",
    .group = "Security",
    .description = "Fine-grained kernel object access rights.",
    .module_path = "kernel/modules/security/capability",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
