#include "module.h"

const UniverseModuleDescriptor universe_module_core_scheduler = {
    .id = "core.scheduler",
    .name = "Cooperative task scheduler",
    .group = "Kernel Core",
    .description = "Single-core cooperative kernel tasks with private stacks and context switching.",
    .module_path = "kernel/modules/core/scheduler",
    .implementation_path = "kernel/task.c; kernel/arch.asm",
    .state = UNIVERSE_MODULE_ACTIVE
};
