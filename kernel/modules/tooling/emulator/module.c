#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_emulator = {
    .id = "tooling.emulator",
    .name = "Emulator smoke tests",
    .group = "Developer Tooling",
    .description = "QEMU boot test checking kernel initialization and runtime self-tests.",
    .module_path = "kernel/modules/tooling/emulator",
    .implementation_path = "scripts/boot-smoke-test.sh",
    .state = UNIVERSE_MODULE_ACTIVE
};
