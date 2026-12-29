#include "module.h"

const UniverseModuleDescriptor universe_module_network_arp = {
    .id = "network.arp",
    .name = "Address resolution",
    .group = "Networking",
    .description = "IPv4-to-MAC address resolution and neighbour cache.",
    .module_path = "kernel/modules/network/arp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
