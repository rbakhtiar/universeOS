#include "module.h"

const UniverseModuleDescriptor universe_module_network_ipv4 = {
    .id = "network.ipv4",
    .name = "IPv4 layer",
    .group = "Networking",
    .description = "IPv4 packet parsing, routing, and fragmentation policy.",
    .module_path = "kernel/modules/network/ipv4",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
