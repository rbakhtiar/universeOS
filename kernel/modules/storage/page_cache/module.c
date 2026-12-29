#include "module.h"

const UniverseModuleDescriptor universe_module_storage_page_cache = {
    .id = "storage.page_cache",
    .name = "File page cache",
    .group = "Storage Devices",
    .description = "Caching of file-backed pages and writeback policies.",
    .module_path = "kernel/modules/storage/page_cache",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
