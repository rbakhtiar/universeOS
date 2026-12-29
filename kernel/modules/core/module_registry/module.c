#include "module.h"

const UniverseModuleDescriptor universe_module_core_module_registry = {
    .id = "core.module_registry",
    .name = "Kernel module catalogue",
    .group = "Kernel Core",
    .description = "Compile-time catalogue of subsystem descriptors and implementation status.",
    .module_path = "kernel/modules/core/module_registry",
    .implementation_path = "kernel/modules/catalog.c; kernel/modules/*/*/module.c",
    .state = UNIVERSE_MODULE_ACTIVE
};
