#include "module.h"

const UniverseModuleDescriptor universe_module_core_smp = {
    .id = "core.smp",
    .name = "Multiprocessor startup",
    .group = "Kernel Core",
    .description = "AP startup, per-CPU state, synchronization, and cross-CPU scheduling.",
    .module_path = "kernel/modules/core/smp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
