#include "module.h"

const UniverseModuleDescriptor universe_module_core_syscalls = {
    .id = "core.syscalls",
    .name = "System-call ABI",
    .group = "Kernel Core",
    .description = "Future user-to-kernel call boundary with validated arguments and return codes.",
    .module_path = "kernel/modules/core/syscalls",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
