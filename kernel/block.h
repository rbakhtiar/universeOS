#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_BLOCK_MAX_DEVICES 8U
#define UNIVERSE_BLOCK_NAME_MAX 31U

typedef struct UniverseBlockDeviceOps {
    int (*read)(void *context, uint64_t lba, uint32_t sector_count,
                void *buffer);
    int (*write)(void *context, uint64_t lba, uint32_t sector_count,
                 const void *buffer);
    int (*flush)(void *context);
} UniverseBlockDeviceOps;

typedef struct UniverseBlockDeviceInfo {
    uint32_t device_id;
    char name[UNIVERSE_BLOCK_NAME_MAX + 1U];
    uint32_t sector_size;
    uint64_t sector_count;
    uint8_t read_only;
} UniverseBlockDeviceInfo;

/*
 * Register a single-core block endpoint. Sector size must be a power of two
 * from 512 through 4096 bytes. The caller owns the operations/context lifetime.
 */
int universe_block_register(const char *name, uint32_t sector_size,
                            uint64_t sector_count,
                            const UniverseBlockDeviceOps *operations,
                            void *context, uint32_t *device_id_out);
int universe_block_unregister(uint32_t device_id);
uint32_t universe_block_count(void);
int universe_block_get_info(uint32_t device_id,
                            UniverseBlockDeviceInfo *info_out);

/* Transfers are whole-sector operations; zero-sector transfers are no-ops. */
int universe_block_read(uint32_t device_id, uint64_t lba,
                        uint32_t sector_count, void *buffer);
int universe_block_write(uint32_t device_id, uint64_t lba,
                         uint32_t sector_count, const void *buffer);
int universe_block_flush(uint32_t device_id);

#ifdef __cplusplus
}
#endif

#ifdef UNIVERSE_BLOCK_TEST
void universe_block_test_set_next_id(uint32_t id);
#endif
