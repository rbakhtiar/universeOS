#include "module.h"

const UniverseModuleDescriptor universe_module_security_audit = {
    .id = "security.audit",
    .name = "Security audit log",
    .group = "Security",
    .description = "Structured record of privileged and security-sensitive operations.",
    .module_path = "kernel/modules/security/audit",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
