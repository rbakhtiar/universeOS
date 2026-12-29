#include "module.h"

const UniverseModuleDescriptor universe_module_storage_health = {
    .id = "storage.health",
    .name = "Storage health monitor",
    .group = "Storage Devices",
    .description = "Device error counters, timeouts, and health reporting.",
    .module_path = "kernel/modules/storage/health",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
