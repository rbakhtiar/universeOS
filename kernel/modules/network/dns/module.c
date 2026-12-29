#include "module.h"

const UniverseModuleDescriptor universe_module_network_dns = {
    .id = "network.dns",
    .name = "DNS resolver",
    .group = "Networking",
    .description = "Name resolution with bounded parsing and caching.",
    .module_path = "kernel/modules/network/dns",
    .implementation_path = "",
    .state = UNIVERSE_MODULE_PLANNED
};
