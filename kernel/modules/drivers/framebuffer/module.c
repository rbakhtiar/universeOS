#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_framebuffer = {
    .id = "drivers.framebuffer",
    .name = "Framebuffer output",
    .group = "Hardware Drivers",
    .description = "Limine framebuffer validation and direct pixel rendering.",
    .module_path = "kernel/modules/drivers/framebuffer",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
