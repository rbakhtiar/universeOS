#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int universe_ps2_initialize_mouse(void);
int universe_ps2_poll(uint8_t *source_out, uint8_t *value_out);
#ifdef __cplusplus
}
#endif
