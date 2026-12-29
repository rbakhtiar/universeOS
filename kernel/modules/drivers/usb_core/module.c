#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_usb_core = {
    .id = "drivers.usb_core",
    .name = "USB host framework",
    .group = "Hardware Drivers",
    .description = "Host-controller abstraction and USB device enumeration.",
    .module_path = "kernel/modules/drivers/usb_core",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
