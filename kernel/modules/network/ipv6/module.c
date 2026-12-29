#include "module.h"

const UniverseModuleDescriptor universe_module_network_ipv6 = {
    .id = "network.ipv6",
    .name = "IPv6 layer",
    .group = "Networking",
    .description = "IPv6 addressing, extension-header parsing, and neighbour discovery.",
    .module_path = "kernel/modules/network/ipv6",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
