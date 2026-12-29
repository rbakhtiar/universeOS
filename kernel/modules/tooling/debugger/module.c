#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_debugger = {
    .id = "tooling.debugger",
    .name = "Kernel debugger",
    .group = "Developer Tooling",
    .description = "Breakpoint, symbol, and register inspection support.",
    .module_path = "kernel/modules/tooling/debugger",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
