#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_ci = {
    .id = "tooling.ci",
    .name = "Continuous integration",
    .group = "Developer Tooling",
    .description = "GitHub Actions build, host tests, release verification, and artifact upload.",
    .module_path = "kernel/modules/tooling/ci",
    .implementation_path = ".github/workflows/build.yml",
    .state = UNIVERSE_MODULE_ACTIVE
};
