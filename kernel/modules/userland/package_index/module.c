#include "module.h"

const UniverseModuleDescriptor universe_module_userland_package_index = {
    .id = "userland.package_index",
    .name = "Package index",
    .group = "User Space",
    .description = "Existing package catalogue and index tooling.",
    .module_path = "kernel/modules/userland/package_index",
    .implementation_path = "tools/PackageIndex/PackageIndex.java; packages/index.psv",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
