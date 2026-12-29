#include "module.h"

const UniverseModuleDescriptor universe_module_storage_nvme = {
    .id = "storage.nvme",
    .name = "NVMe controller",
    .group = "Storage Devices",
    .description = "PCI NVMe queue setup, namespaces, and asynchronous I/O.",
    .module_path = "kernel/modules/storage/nvme",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
