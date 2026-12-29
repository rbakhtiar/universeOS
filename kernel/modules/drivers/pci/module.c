#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_pci = {
    .id = "drivers.pci",
    .name = "PCI enumeration",
    .group = "Hardware Drivers",
    .description = "PCI configuration-space scanning and device identification.",
    .module_path = "kernel/modules/drivers/pci",
    .implementation_path = "kernel/pci.c",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
