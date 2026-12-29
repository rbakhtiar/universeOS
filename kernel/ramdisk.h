#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_RAMDISK_MAX_DEVICES 4U

/*
 * Register caller-owned memory as a whole-sector block device.
 * The backing memory must remain valid until the returned ID is unregistered.
 */
int universe_ramdisk_register(const char *name, void *memory,
                              uint64_t byte_size, uint32_t sector_size,
                              int read_only, uint32_t *device_id_out);
int universe_ramdisk_unregister(uint32_t device_id);
uint32_t universe_ramdisk_count(void);

#ifdef __cplusplus
}
#endif
