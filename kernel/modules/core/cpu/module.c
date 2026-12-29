#include "module.h"

const UniverseModuleDescriptor universe_module_core_cpu = {
    .id = "core.cpu",
    .name = "CPU discovery",
    .group = "Kernel Core",
    .description = "CPUID feature discovery and processor identity reporting.",
    .module_path = "kernel/modules/core/cpu",
    .implementation_path = "kernel/src/cpu.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
