#include "module.h"

const UniverseModuleDescriptor universe_module_core_clock = {
    .id = "core.clock",
    .name = "System clock and timers",
    .group = "Kernel Core",
    .description = "PIT tick source and timer-device reporting; high-resolution clocks remain future work.",
    .module_path = "kernel/modules/core/clock",
    .implementation_path = "kernel/interrupts.cpp; kernel/device.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
