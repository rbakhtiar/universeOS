#include "runtime.h"
#include "task.h"

static int scheduler_initialize(void *context) {
    (void)context;
    return universe_task_current_id() == 0;
}

static int scheduler_self_test(void *context) {
    (void)context;
    return universe_task_current_id() == 0;
}

static const char *const dependencies[] = {"core.clock"};

const UniverseModuleOps universe_module_ops_core_scheduler = {
    .initialize = scheduler_initialize,
    .self_test = scheduler_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
