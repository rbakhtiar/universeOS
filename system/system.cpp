#include <stdint.h>

namespace UniverseSystem {

enum Service : uint8_t {
    MEMORY,
    PROCESS,
    DISPLAY,
    INPUT,
    FILESYSTEM,
    SERVICE_COUNT
};

static bool services[SERVICE_COUNT] = {};

void initialize() {
    for (uint8_t i = 0; i < SERVICE_COUNT; i++) {
        services[i] = false;
    }
}

void enable(Service service) {
    if (service < SERVICE_COUNT) {
        services[service] = true;
    }
}

bool is_enabled(Service service) {
    return service < SERVICE_COUNT && services[service];
}

uint8_t active_services() {
    uint8_t count = 0;

    for (uint8_t i = 0; i < SERVICE_COUNT; i++) {
        if (services[i]) count++;
    }

    return count;
}

}
