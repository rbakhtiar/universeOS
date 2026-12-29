#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_metrics = {
    .id = "tooling.metrics",
    .name = "Build and system metrics",
    .group = "Developer Tooling",
    .description = "Existing metrics prototype; not integrated into kernel runtime.",
    .module_path = "kernel/modules/tooling/metrics",
    .implementation_path = "tools/metrics.R",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
