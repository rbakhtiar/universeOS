#include "runtime.h"
#include "memory.h"
#include "vmm.h"

static int virtual_initialize(void *context) {
    (void)context;
    return universe_vmm_root_physical() != 0;
}

static int virtual_self_test(void *context) {
    (void)context;
    const uint64_t physical = universe_page_alloc_zero();
    if (physical == 0)
        return 0;

    void *virtual_address = universe_phys_to_virt(physical);
    uint64_t translated = 0;
    const int valid = virtual_address &&
        universe_vmm_translate((uint64_t)(uintptr_t)virtual_address,
                               &translated) &&
        translated == physical;

    const int freed = universe_page_free(physical);
    return valid && freed;
}

static const char *const dependencies[] = {"memory.physical"};

const UniverseModuleOps universe_module_ops_memory_virtual = {
    .initialize = virtual_initialize,
    .self_test = virtual_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
