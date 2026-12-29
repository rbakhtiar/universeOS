#include "module.h"

const UniverseModuleDescriptor universe_module_userland_runtime = {
    .id = "userland.runtime",
    .name = "Process runtime",
    .group = "User Space",
    .description = "Existing process/message prototype; not yet a user-mode execution environment.",
    .module_path = "kernel/modules/userland/runtime",
    .implementation_path = "system/runtime.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
