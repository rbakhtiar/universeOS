#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_tracing = {
    .id = "tooling.tracing",
    .name = "Kernel tracing",
    .group = "Developer Tooling",
    .description = "Tracepoints, ring buffers, and event correlation.",
    .module_path = "kernel/modules/tooling/tracing",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
