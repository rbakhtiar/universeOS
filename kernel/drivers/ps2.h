#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
int universe_ps2_initialize_mouse(void);
typedef struct UniversePs2Event { uint8_t source; uint8_t value; } UniversePs2Event;
int universe_ps2_poll(uint8_t *source_out, uint8_t *value_out);
int universe_ps2_read_event(void *context, void *buffer, size_t size);
#ifdef __cplusplus
}
#endif
