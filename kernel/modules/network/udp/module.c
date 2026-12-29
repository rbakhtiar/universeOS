#include "module.h"

const UniverseModuleDescriptor universe_module_network_udp = {
    .id = "network.udp",
    .name = "UDP transport",
    .group = "Networking",
    .description = "Datagram socket transport and checksum validation.",
    .module_path = "kernel/modules/network/udp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
