#include "module.h"

const UniverseModuleDescriptor universe_module_userland_libc = {
    .id = "userland.libc",
    .name = "C library",
    .group = "User Space",
    .description = "User-space ABI wrappers, memory routines, and formatted I/O.",
    .module_path = "kernel/modules/userland/libc",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
