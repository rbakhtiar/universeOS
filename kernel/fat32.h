#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_FAT32_MAX_PATH 255U

typedef struct UniverseFat32Info {
    uint32_t device_id;
    uint32_t sector_size;
    uint32_t sectors_per_cluster;
    uint32_t active_fat;
    uint32_t root_cluster;
    uint64_t volume_start_lba;
    uint64_t volume_sector_count;
    uint64_t cluster_count;
    uint8_t read_only;
} UniverseFat32Info;

/* Mount a FAT32 volume from LBA 0 of a block device. */
int universe_fat32_mount(uint32_t device_id);
/* Mount a FAT32 partition/range within a block device (for GPT partitions). */
int universe_fat32_mount_partition(uint32_t device_id, uint64_t first_lba,
                                   uint64_t sector_count);
int universe_fat32_unmount(void);
int universe_fat32_is_mounted(void);
int universe_fat32_get_info(UniverseFat32Info *info_out);

/*
 * Read-only 8.3 path lookup. Directories and regular files are supported;
 * long-file-name directory entries are skipped. Returns 1 on success.
 */
int universe_fat32_stat(const char *path, uint64_t *size_out,
                        uint8_t *attributes_out);
/* List 8.3 entry names, one per line; returns bytes written or -1. */
int64_t universe_fat32_list_directory(const char *path, char *buffer,
                                      uint64_t capacity);
/* Returns bytes read, 0 at EOF/for zero length, or -1 on lookup/I/O/corruption. */
int64_t universe_fat32_read_file(const char *path, uint64_t offset,
                                 void *buffer, uint64_t length);

#ifdef __cplusplus
}
#endif
