#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_release = {
    .id = "tooling.release",
    .name = "Release integrity",
    .group = "Developer Tooling",
    .description = "SHA-256 release manifest generation and verification.",
    .module_path = "kernel/modules/tooling/release",
    .implementation_path = "tools/release/manifest.rb; tools/release/verify.rb",
    .state = UNIVERSE_MODULE_ACTIVE
};
