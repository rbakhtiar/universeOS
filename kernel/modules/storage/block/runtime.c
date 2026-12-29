#include "runtime.h"
#include "block.h"

static int block_initialize(void *context) {
    (void)context;
    return universe_block_init();
}

static int block_self_test(void *context) {
    (void)context;
    return universe_block_count() <= UNIVERSE_BLOCK_MAX_DEVICES;
}

const UniverseModuleOps universe_module_ops_storage_block = {
    .initialize = block_initialize,
    .self_test = block_self_test,
    .shutdown = 0,
    .context = 0,
    .dependencies = 0,
    .dependency_count = 0
};
