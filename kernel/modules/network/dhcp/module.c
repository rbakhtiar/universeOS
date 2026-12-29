#include "module.h"

const UniverseModuleDescriptor universe_module_network_dhcp = {
    .id = "network.dhcp",
    .name = "DHCP client",
    .group = "Networking",
    .description = "Dynamic IPv4 address and network configuration.",
    .module_path = "kernel/modules/network/dhcp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
