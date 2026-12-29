#pragma once

#include <stdint.h>

#include "block.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_GPT_MAX_PARTITIONS 32U
#define UNIVERSE_GPT_NAME_MAX 36U

typedef struct UniverseGptPartition {
    uint8_t type_guid[16];
    uint8_t unique_guid[16];
    uint64_t first_lba;
    uint64_t last_lba;
    uint64_t attributes;
    char name[UNIVERSE_GPT_NAME_MAX + 1U];
} UniverseGptPartition;

typedef struct UniverseGptInfo {
    uint32_t device_id;
    uint32_t sector_size;
    uint32_t partition_count;
    uint64_t current_header_lba;
    uint64_t backup_header_lba;
    uint64_t first_usable_lba;
    uint64_t last_usable_lba;
    uint8_t used_backup_header;
} UniverseGptInfo;

/*
 * Read and validate a GPT (primary first, backup as fallback). The scanner
 * never writes to the device. It rejects malformed headers/tables, out-of-range
 * entries, duplicate partition GUIDs, overlaps, and tables exceeding its bound.
 */
int universe_gpt_scan(uint32_t device_id);
uint32_t universe_gpt_count(void);
int universe_gpt_get(uint32_t index, UniverseGptPartition *partition_out);
int universe_gpt_get_info(UniverseGptInfo *info_out);

#ifdef __cplusplus
}
#endif
