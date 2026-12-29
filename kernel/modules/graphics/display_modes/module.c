#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_display_modes = {
    .id = "graphics.display_modes",
    .name = "Display modes",
    .group = "Graphics and Desktop",
    .description = "Resolution enumeration, mode selection, and display validation.",
    .module_path = "kernel/modules/graphics/display_modes",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
