#include "module.h"

const UniverseModuleDescriptor universe_module_core_serial = {
    .id = "core.serial",
    .name = "Serial diagnostics",
    .group = "Kernel Core",
    .description = "COM1 initialization and serial output for boot diagnostics.",
    .module_path = "kernel/modules/core/serial",
    .implementation_path = "kernel/src/serial.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
