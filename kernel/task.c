#include <stdint.h>
#include <stddef.h>

#include "task.h"

#define UNIVERSE_TASK_MAX 8U
#define UNIVERSE_TASK_STACK_SIZE 16384U

typedef enum UniverseTaskState {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_FINISHED
} UniverseTaskState;

typedef struct UniverseTask {
    uintptr_t saved_stack_pointer;
    UniverseTaskEntry entry;
    void *argument;
    uint32_t id;
    UniverseTaskState state;
    uint8_t stack[UNIVERSE_TASK_STACK_SIZE] __attribute__((aligned(16)));
} UniverseTask;

static UniverseTask tasks[UNIVERSE_TASK_MAX];
static uintptr_t kernel_stack_pointer = 0;
static int32_t current_task = -1;
static uint32_t next_task_id = 1;
static int scheduler_ready = 0;

extern void universe_context_switch(uintptr_t *old_stack_pointer,
                                     uintptr_t new_stack_pointer);

static int find_next_ready(int32_t previous) {
    const uint32_t start =
        previous < 0 ? 0U : (uint32_t)(previous + 1) % UNIVERSE_TASK_MAX;

    for (uint32_t step = 0; step < UNIVERSE_TASK_MAX; ++step) {
        const uint32_t index = (start + step) % UNIVERSE_TASK_MAX;
        if (tasks[index].state == TASK_READY)
            return (int)index;
    }

    return -1;
}

static int has_ready_tasks(void) {
    for (uint32_t i = 0; i < UNIVERSE_TASK_MAX; ++i) {
        if (tasks[i].state == TASK_READY)
            return 1;
    }
    return 0;
}

static void task_bootstrap(void) {
    if (current_task >= 0 &&
        current_task < (int32_t)UNIVERSE_TASK_MAX) {
        UniverseTask *task = &tasks[current_task];
        UniverseTaskEntry entry = task->entry;
        void *argument = task->argument;

        if (entry)
            entry(argument);

        task->state = TASK_FINISHED;
    }

    /* Finished tasks never resume; yield back to another task or the kernel. */
    for (;;)
        universe_task_yield();
}

void universe_task_init(void) {
    /*
     * tasks[] is static .bss storage and therefore begins zero-initialized.
     * This avoids a large pre-FPU clearing loop during early kernel startup.
     */
    kernel_stack_pointer = 0;
    current_task = -1;
    next_task_id = 1;
    scheduler_ready = 1;
}

int universe_task_create(UniverseTaskEntry entry, void *argument) {
    if (!scheduler_ready)
        universe_task_init();

    if (!entry)
        return 0;

    for (uint32_t i = 0; i < UNIVERSE_TASK_MAX; ++i) {
        UniverseTask *task = &tasks[i];

        if (task->state != TASK_UNUSED)
            continue;

        uintptr_t top =
            (uintptr_t)&task->stack[UNIVERSE_TASK_STACK_SIZE];
        top &= ~(uintptr_t)0xFULL;
        top -= sizeof(uintptr_t); /* SysV function-entry RSP is 8 mod 16. */

        uintptr_t *stack = (uintptr_t *)top;

        /* Layout expected by universe_context_switch's six register pops. */
        *--stack = (uintptr_t)task_bootstrap; /* return address */
        *--stack = 0; /* rbx */
        *--stack = 0; /* rbp */
        *--stack = 0; /* r12 */
        *--stack = 0; /* r13 */
        *--stack = 0; /* r14 */
        *--stack = 0; /* r15 */

        task->saved_stack_pointer = (uintptr_t)stack;
        task->entry = entry;
        task->argument = argument;
        task->id = next_task_id++;
        if (next_task_id == 0)
            next_task_id = 1;
        task->state = TASK_READY;
        return (int)task->id;
    }

    return 0;
}

void universe_task_yield(void) {
    if (!scheduler_ready)
        return;

    const int32_t previous = current_task;

    if (previous >= 0 &&
        tasks[previous].state == TASK_RUNNING)
        tasks[previous].state = TASK_READY;

    const int next = find_next_ready(previous);

    if (next < 0) {
        if (previous >= 0 && kernel_stack_pointer != 0) {
            current_task = -1;
            universe_context_switch(&tasks[previous].saved_stack_pointer,
                                    kernel_stack_pointer);
        }
        return;
    }

    current_task = next;
    tasks[next].state = TASK_RUNNING;

    if (previous < 0) {
        universe_context_switch(&kernel_stack_pointer,
                                tasks[next].saved_stack_pointer);
    } else {
        universe_context_switch(&tasks[previous].saved_stack_pointer,
                                tasks[next].saved_stack_pointer);
    }
}

void universe_task_run_until_idle(void) {
    while (has_ready_tasks())
        universe_task_yield();
}

uint32_t universe_task_current_id(void) {
    if (current_task < 0 ||
        current_task >= (int32_t)UNIVERSE_TASK_MAX)
        return 0;

    return tasks[current_task].id;
}
