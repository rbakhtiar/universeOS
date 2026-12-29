#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_input_events = {
    .id = "graphics.input_events",
    .name = "Desktop input events",
    .group = "Graphics and Desktop",
    .description = "Keyboard and mouse events delivered to desktop interaction logic.",
    .module_path = "kernel/modules/graphics/input_events",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
