#include "module.h"

const UniverseModuleDescriptor universe_module_storage_partition = {
    .id = "storage.partition",
    .name = "Partition parser",
    .group = "Storage Devices",
    .description = "Read-only GPT validation, backup fallback, and bounded partition metadata.",
    .module_path = "kernel/modules/storage/partition",
    .implementation_path = "kernel/gpt.c",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
