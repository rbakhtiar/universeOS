#include "runtime.h"
#include "device.h"

static int ps2_initialize(void *context) {
    (void)context;
    UniverseDeviceInfo info = {};
    return universe_device_get_info("ps2-controller", &info);
}

static int ps2_self_test(void *context) {
    (void)context;
    UniverseDeviceInfo info = {};
    if (!universe_device_get_info("ps2-controller", &info))
        return 0;

    return info.state == UNIVERSE_DEVICE_ONLINE ||
           info.state == UNIVERSE_DEVICE_DEGRADED;
}

static const char *const dependencies[] = {"core.interrupts"};

const UniverseModuleOps universe_module_ops_drivers_ps2 = {
    .initialize = ps2_initialize,
    .self_test = ps2_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
