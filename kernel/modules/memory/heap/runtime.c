#include "runtime.h"
#include "heap.h"

static int heap_initialize(void *context) {
    (void)context;
    return 1;
}

static int heap_self_test(void *context) {
    (void)context;
    volatile unsigned char *memory =
        (volatile unsigned char *)universe_kmalloc(48);

    if (!memory)
        return 0;

    memory[0] = 0xA5;
    memory[47] = 0x5A;
    const int valid = memory[0] == 0xA5 && memory[47] == 0x5A;
    const int freed = universe_kfree((void *)memory);
    return valid && freed;
}

static const char *const dependencies[] = {"memory.physical"};

const UniverseModuleOps universe_module_ops_memory_heap = {
    .initialize = heap_initialize,
    .self_test = heap_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
