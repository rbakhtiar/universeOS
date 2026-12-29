#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_usb_hid = {
    .id = "drivers.usb_hid",
    .name = "USB HID input",
    .group = "Hardware Drivers",
    .description = "Keyboard and mouse reports over USB HID.",
    .module_path = "kernel/modules/drivers/usb_hid",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
