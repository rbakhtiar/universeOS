#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "task.h"

static void noop_task(void *argument) {
    (void)argument;
}

/* Host tests validate scheduler state without emulating assembly stack swaps. */
void universe_context_switch(uintptr_t *old_stack_pointer,
                             uintptr_t new_stack_pointer) {
    (void)new_stack_pointer;
    if (old_stack_pointer)
        *old_stack_pointer = (uintptr_t)0x1000;
}

int main(void) {
    universe_task_init();

    assert(universe_task_create(0, 0) == 0);

    uint32_t ids[8];
    for (uint32_t i = 0; i < 8; ++i) {
        int id = universe_task_create(noop_task, (void *)(uintptr_t)i);
        assert(id > 0);
        ids[i] = (uint32_t)id;
    }

    /* Capacity is bounded, and exhausted creation must fail cleanly. */
    assert(universe_task_create(noop_task, 0) == 0);

    /* Simulate tasks that have returned, while still on the host/kernel stack. */
    for (uint32_t i = 0; i < 8; ++i)
        assert(universe_task_test_mark_finished(ids[i]) == 1);

    assert(universe_task_test_mark_finished(ids[0]) == 0);
    assert(universe_task_test_reap_finished() == 8);
    assert(universe_task_test_reap_finished() == 0);
    assert(universe_task_current_id() == 0);

    /* Reaped task slots are reusable; task IDs remain monotonic. */
    int replacement = universe_task_create(noop_task, 0);
    assert(replacement == 9);

    for (uint32_t i = 0; i < 7; ++i)
        assert(universe_task_create(noop_task, 0) > 0);
    assert(universe_task_create(noop_task, 0) == 0);

    puts("UniverseOS cooperative task scheduler tests: PASS");
    return 0;
}
