#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_acpi = {
    .id = "drivers.acpi",
    .name = "ACPI tables",
    .group = "Hardware Drivers",
    .description = "RSDP/RSDT/XSDT discovery and hardware description parsing.",
    .module_path = "kernel/modules/drivers/acpi",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
