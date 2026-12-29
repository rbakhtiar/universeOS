#include "runtime.h"

static int boot_initialize(void *context) {
    (void)context;
    return 1;
}

static int boot_self_test(void *context) {
    (void)context;
    size_t count = 0;
    return universe_module_catalog(&count) != 0 &&
           count == UNIVERSE_MODULE_EXPECTED_COUNT;
}

const UniverseModuleOps universe_module_ops_core_boot = {
    .initialize = boot_initialize,
    .self_test = boot_self_test
};
