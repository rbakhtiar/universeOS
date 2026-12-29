#include "module.h"

const UniverseModuleDescriptor universe_module_tooling_image_builder = {
    .id = "tooling.image_builder",
    .name = "Image builder",
    .group = "Developer Tooling",
    .description = "Existing build helper prototype for system image preparation.",
    .module_path = "kernel/modules/tooling/image_builder",
    .implementation_path = "tools/build.rb",
    .state = UNIVERSE_MODULE_EXPERIMENTAL
};
