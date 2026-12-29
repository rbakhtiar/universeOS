#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_font = {
    .id = "graphics.font",
    .name = "Bitmap font renderer",
    .group = "Graphics and Desktop",
    .description = "Embedded bitmap glyphs and scaled text rendering.",
    .module_path = "kernel/modules/graphics/font",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
