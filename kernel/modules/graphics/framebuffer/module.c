#include "module.h"

const UniverseModuleDescriptor universe_module_graphics_framebuffer = {
    .id = "graphics.framebuffer",
    .name = "Framebuffer renderer",
    .group = "Graphics and Desktop",
    .description = "Pixel output, clipping, and framebuffer-backed graphics.",
    .module_path = "kernel/modules/graphics/framebuffer",
    .implementation_path = "kernel/kernel.cpp",
    .state = UNIVERSE_MODULE_ACTIVE
};
