#include "runtime.h"

extern uint64_t universe_interrupt_timer_ticks(void);

static int clock_initialize(void *context) {
    (void)context;
    return universe_interrupt_timer_ticks() >= 3;
}

static int clock_self_test(void *context) {
    (void)context;
    const uint64_t before = universe_interrupt_timer_ticks();
    return before > 0 && universe_interrupt_timer_ticks() >= before;
}

static const char *const dependencies[] = {"core.interrupts"};

const UniverseModuleOps universe_module_ops_core_clock = {
    .initialize = clock_initialize,
    .self_test = clock_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
