#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_compositor = {
    .id = "graphics.compositor",
    .name = "Desktop compositor",
    .group = "Graphics and Desktop",
    .description = "Layer composition, damage regions, and frame scheduling.",
    .module_path = "kernel/modules/graphics/compositor",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
