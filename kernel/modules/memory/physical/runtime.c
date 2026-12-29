#include "runtime.h"
#include "memory.h"

static int physical_initialize(void *context) {
    (void)context;
    return universe_memory_total_pages() > 0;
}

static int physical_self_test(void *context) {
    (void)context;
    const uint64_t before = universe_memory_free_pages();
    const uint64_t page = universe_page_alloc();

    if (page == 0)
        return 0;

    if (!universe_page_free(page))
        return 0;

    return universe_memory_free_pages() == before;
}

static const char *const dependencies[] = {"core.boot"};

const UniverseModuleOps universe_module_ops_memory_physical = {
    .initialize = physical_initialize,
    .self_test = physical_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
