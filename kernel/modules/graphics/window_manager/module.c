#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_window_manager = {
    .id = "graphics.window_manager",
    .name = "Window manager",
    .group = "Graphics and Desktop",
    .description = "Existing desktop window state and layout prototype.",
    .module_path = "kernel/modules/graphics/window_manager",
    .implementation_path = "desktop/desktop.cpp; kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
