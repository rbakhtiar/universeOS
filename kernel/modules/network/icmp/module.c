#include "module.h"

const UniverseModuleDescriptor universe_module_network_icmp = {
    .id = "network.icmp",
    .name = "ICMP diagnostics",
    .group = "Networking",
    .description = "Ping, error reporting, and path MTU support.",
    .module_path = "kernel/modules/network/icmp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
