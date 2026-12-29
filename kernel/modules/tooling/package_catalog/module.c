#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_package_catalog = {
    .id = "tooling.package_catalog",
    .name = "Package catalogue tools",
    .group = "Developer Tooling",
    .description = "Existing package listing and index utilities.",
    .module_path = "kernel/modules/tooling/package_catalog",
    .implementation_path = "packages/catalog.txt; tools/packages.java",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
