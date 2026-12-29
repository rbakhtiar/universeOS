#include "runtime.h"

extern uint64_t universe_interrupt_timer_ticks(void);

static int interrupts_initialize(void *context) {
    (void)context;
    return universe_interrupt_timer_ticks() >= 3;
}

static int interrupts_self_test(void *context) {
    (void)context;
    return universe_interrupt_timer_ticks() > 0;
}

static const char *const dependencies[] = {"core.boot"};

const UniverseModuleOps universe_module_ops_core_interrupts = {
    .initialize = interrupts_initialize,
    .self_test = interrupts_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
