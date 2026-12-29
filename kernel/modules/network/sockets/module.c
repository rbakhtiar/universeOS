#include "module.h"

const UniverseModuleDescriptor universe_module_network_sockets = {
    .id = "network.sockets",
    .name = "Socket API",
    .group = "Networking",
    .description = "User-facing network endpoint API and buffer ownership.",
    .module_path = "kernel/modules/network/sockets",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
