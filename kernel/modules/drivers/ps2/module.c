#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_ps2 = {
    .id = "drivers.ps2",
    .name = "PS/2 controller",
    .group = "Hardware Drivers",
    .description = "Polling controller driver with bounded waits and mouse initialization.",
    .module_path = "kernel/modules/drivers/ps2",
    .implementation_path = "kernel/drivers/ps2.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
