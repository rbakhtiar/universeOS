#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*UniverseTaskEntry)(void *argument);

void universe_task_init(void);
int universe_task_create(UniverseTaskEntry entry, void *argument);
void universe_task_yield(void);
void universe_task_run_until_idle(void);
uint32_t universe_task_current_id(void);

#ifdef __cplusplus
}
#endif
