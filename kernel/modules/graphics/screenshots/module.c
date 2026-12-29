#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_screenshots = {
    .id = "graphics.screenshots",
    .name = "Screenshot capture",
    .group = "Graphics and Desktop",
    .description = "Framebuffer capture and image encoding.",
    .module_path = "kernel/modules/graphics/screenshots",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
