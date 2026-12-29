#include "module.h"

const UniverseModuleDescriptor universe_module_network_ethernet = {
    .id = "network.ethernet",
    .name = "Ethernet framing",
    .group = "Networking",
    .description = "Network interface frame send/receive abstraction.",
    .module_path = "kernel/modules/network/ethernet",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
