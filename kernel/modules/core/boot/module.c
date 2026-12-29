#include "module.h"

const UniverseModuleDescriptor universe_module_core_boot = {
    .id = "core.boot",
    .name = "Boot and kernel entry",
    .group = "Kernel Core",
    .description = "Limine requests, entry assembly, early kernel initialization.",
    .module_path = "kernel/modules/core/boot",
    .implementation_path = "kernel/kernel.cpp; kernel/arch.asm",
    .state = UNIVERSE_MODULE_ACTIVE
};
