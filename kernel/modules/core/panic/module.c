#include "module.h"

const UniverseModuleDescriptor universe_module_core_panic = {
    .id = "core.panic",
    .name = "Kernel panic path",
    .group = "Kernel Core",
    .description = "Fatal error reporting, assertion failures, and safe CPU halt.",
    .module_path = "kernel/modules/core/panic",
    .implementation_path = "kernel/panic.c; kernel/console.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
