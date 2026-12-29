#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_keyboard = {
    .id = "drivers.keyboard",
    .name = "Keyboard input",
    .group = "Hardware Drivers",
    .description = "Current scan-code translation and keyboard state handling.",
    .module_path = "kernel/modules/drivers/keyboard",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
