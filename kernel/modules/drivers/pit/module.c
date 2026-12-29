#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_pit = {
    .id = "drivers.pit",
    .name = "Programmable interval timer",
    .group = "Hardware Drivers",
    .description = "PIT channel 0 configured for a 100 Hz IRQ tick.",
    .module_path = "kernel/modules/drivers/pit",
    .implementation_path = "kernel/interrupts.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
