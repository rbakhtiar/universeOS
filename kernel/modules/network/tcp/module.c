#include "module.h"

const UniverseModuleDescriptor universe_module_network_tcp = {
    .id = "network.tcp",
    .name = "TCP transport",
    .group = "Networking",
    .description = "Reliable streams, congestion control, and retransmission timers.",
    .module_path = "kernel/modules/network/tcp",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
