#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_mouse = {
    .id = "drivers.mouse",
    .name = "Mouse input",
    .group = "Hardware Drivers",
    .description = "Current three-byte PS/2 packet decoding and pointer state.",
    .module_path = "kernel/modules/drivers/mouse",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
