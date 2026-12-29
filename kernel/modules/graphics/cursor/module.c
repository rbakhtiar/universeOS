#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_cursor = {
    .id = "graphics.cursor",
    .name = "Mouse cursor",
    .group = "Graphics and Desktop",
    .description = "Software pointer state and cursor drawing.",
    .module_path = "kernel/modules/graphics/cursor",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
