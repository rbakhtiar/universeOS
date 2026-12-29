#include "module.h"

const UniverseModuleDescriptor universe_module_drivers_audio = {
    .id = "drivers.audio",
    .name = "Audio subsystem",
    .group = "Hardware Drivers",
    .description = "PCM output abstraction and hardware-specific audio drivers.",
    .module_path = "kernel/modules/drivers/audio",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
