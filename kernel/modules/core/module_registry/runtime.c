#include "runtime.h"

static int registry_initialize(void *context) {
    (void)context;
    size_t count = 0;
    return universe_module_catalog(&count) != 0 &&
           count == UNIVERSE_MODULE_EXPECTED_COUNT;
}

static int registry_self_test(void *context) {
    (void)context;
    size_t count = 0;
    const UniverseModuleDescriptor *const *catalog =
        universe_module_catalog(&count);

    if (!catalog || count != UNIVERSE_MODULE_EXPECTED_COUNT)
        return 0;

    for (size_t i = 0; i < count; ++i) {
        if (!catalog[i] || !catalog[i]->id || !catalog[i]->name ||
            !catalog[i]->module_path)
            return 0;
    }

    return 1;
}

static const char *const dependencies[] = {"core.boot"};

const UniverseModuleOps universe_module_ops_core_module_registry = {
    .initialize = registry_initialize,
    .self_test = registry_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
