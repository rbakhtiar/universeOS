#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_primitives = {
    .id = "graphics.primitives",
    .name = "Graphics primitives",
    .group = "Graphics and Desktop",
    .description = "Rectangle, outline, glyph, and text rendering helpers.",
    .module_path = "kernel/modules/graphics/primitives",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
