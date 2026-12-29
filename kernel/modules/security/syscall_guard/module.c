#include "module.h"

const UniverseModuleDescriptor universe_module_security_syscall_guard = {
    .id = "security.syscall_guard",
    .name = "Syscall validation",
    .group = "Security",
    .description = "Pointer, range, permission, and operation validation at syscall boundaries.",
    .module_path = "kernel/modules/security/syscall_guard",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
