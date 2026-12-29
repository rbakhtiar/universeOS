#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_themes = {
    .id = "graphics.themes",
    .name = "Theme engine",
    .group = "Graphics and Desktop",
    .description = "Colour palette, style tokens, and desktop theme configuration.",
    .module_path = "kernel/modules/graphics/themes",
    .implementation_path = "config/universe.json; kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
