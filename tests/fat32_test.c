#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "block.h"
#include "ramdisk.h"
#include "fat32.h"

#define SECTOR_SIZE 512U
#define VOLUME_SECTORS 70000U
#define PARTITION_OFFSET 4U
#define DISK_SECTORS (VOLUME_SECTORS + PARTITION_OFFSET)
#define RESERVED_SECTORS 32U
#define FAT_SECTORS 550U
#define FAT_COUNT 2U
#define FIRST_DATA (RESERVED_SECTORS + FAT_SECTORS * FAT_COUNT)
#define CLUSTER_COUNT (VOLUME_SECTORS - FIRST_DATA)

static uint8_t disk[(uint64_t)DISK_SECTORS * SECTOR_SIZE];

static void put_le16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void put_le32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static uint8_t *volume_bytes(void) {
    return disk + (uint64_t)PARTITION_OFFSET * SECTOR_SIZE;
}

static uint8_t *volume_sector(uint32_t lba) {
    return volume_bytes() + (uint64_t)lba * SECTOR_SIZE;
}

static void set_fat_entry(uint32_t cluster, uint32_t value) {
    for (uint32_t fat = 0; fat < FAT_COUNT; ++fat) {
        uint8_t *base = volume_sector(
            RESERVED_SECTORS + fat * FAT_SECTORS);
        put_le32(base + (uint64_t)cluster * 4U, value);
    }
}

static void make_entry(uint8_t *entry, const char name[11],
                       uint8_t attributes, uint32_t cluster,
                       uint32_t size) {
    for (uint32_t i = 0; i < 32; ++i)
        entry[i] = 0;
    for (uint32_t i = 0; i < 11; ++i)
        entry[i] = (uint8_t)name[i];
    entry[11] = attributes;
    put_le16(entry + 20, (uint16_t)(cluster >> 16));
    put_le16(entry + 26, (uint16_t)cluster);
    put_le32(entry + 28, size);
}

static void format_volume(void) {
    uint8_t *boot = volume_sector(0);
    boot[0] = 0xEB;
    boot[1] = 0x58;
    boot[2] = 0x90;
    put_le16(boot + 11, SECTOR_SIZE);
    boot[13] = 1;
    put_le16(boot + 14, RESERVED_SECTORS);
    boot[16] = FAT_COUNT;
    put_le16(boot + 17, 0);
    put_le16(boot + 19, 0);
    boot[21] = 0xF8;
    put_le16(boot + 22, 0);
    put_le32(boot + 28, PARTITION_OFFSET);
    put_le32(boot + 32, VOLUME_SECTORS);
    put_le32(boot + 36, FAT_SECTORS);
    put_le16(boot + 40, 0);
    put_le16(boot + 42, 0);
    put_le32(boot + 44, 2);
    put_le16(boot + 48, 1);
    put_le16(boot + 50, 6);
    boot[510] = 0x55;
    boot[511] = 0xAA;

    set_fat_entry(2, 0x0FFFFFFF);
    set_fat_entry(3, 4);
    set_fat_entry(4, 0x0FFFFFFF);
    set_fat_entry(5, 0x0FFFFFFF);
    set_fat_entry(6, 0x0FFFFFFF);
    set_fat_entry(7, 8);
    set_fat_entry(8, 7); /* Deliberate cycle used by corruption test. */

    uint8_t *root = volume_sector(FIRST_DATA);
    root[0] = 0x41; /* LFN slot must be ignored. */
    root[11] = 0x0F;
    make_entry(root + 32, "README  TXT", 0x20, 3, 700);
    make_entry(root + 64, "DOCS       ", 0x10, 5, 0);
    make_entry(root + 96, "LOOP    BIN", 0x20, 7, 1025);
    make_entry(root + 128, "EMPTY   TXT", 0x20, 0, 0);

    uint8_t *docs = volume_sector(FIRST_DATA + 3U);
    make_entry(docs, "NOTES   TXT", 0x20, 6, 6);

    uint8_t *file_first = volume_sector(FIRST_DATA + 1U);
    uint8_t *file_second = volume_sector(FIRST_DATA + 2U);
    for (uint32_t i = 0; i < SECTOR_SIZE; ++i)
        file_first[i] = (uint8_t)(i & 0xFFU);
    for (uint32_t i = 0; i < 188U; ++i)
        file_second[i] = (uint8_t)((SECTOR_SIZE + i) & 0xFFU);

    uint8_t *notes = volume_sector(FIRST_DATA + 4U);
    notes[0] = 'n';
    notes[1] = 'e';
    notes[2] = 's';
    notes[3] = 't';
    notes[4] = 'e';
    notes[5] = 'd';

    for (uint32_t i = 0; i < SECTOR_SIZE; ++i) {
        volume_sector(FIRST_DATA + 5U)[i] = (uint8_t)(0xA0U + (i & 0x0FU));
        volume_sector(FIRST_DATA + 6U)[i] = (uint8_t)(0xB0U + (i & 0x0FU));
    }
}

int main(void) {
    assert(universe_block_init());
    format_volume();

    uint32_t device_id = 0;
    assert(universe_ramdisk_register(
        "fat-test", disk, sizeof(disk), SECTOR_SIZE, 1, &device_id));
    assert(device_id != 0);

    assert(!universe_fat32_mount(device_id));
    assert(!universe_fat32_is_mounted());
    assert(!universe_fat32_mount_partition(
        device_id, PARTITION_OFFSET, VOLUME_SECTORS + 1U));
    assert(universe_fat32_mount_partition(
        device_id, PARTITION_OFFSET, VOLUME_SECTORS));
    assert(universe_fat32_is_mounted());

    UniverseFat32Info info = {0};
    assert(universe_fat32_get_info(&info));
    assert(info.device_id == device_id);
    assert(info.sector_size == SECTOR_SIZE);
    assert(info.sectors_per_cluster == 1);
    assert(info.volume_start_lba == PARTITION_OFFSET);
    assert(info.cluster_count == CLUSTER_COUNT);
    assert(info.root_cluster == 2);
    assert(info.read_only == 1);

    uint64_t size = 0;
    uint8_t attributes = 0;
    uint8_t output[32] = {0};
    assert(universe_fat32_stat("/", &size, &attributes));
    assert((attributes & 0x10U) != 0);
    assert(universe_fat32_stat("/readme.txt", &size, &attributes));
    assert(size == 700 && (attributes & 0x10U) == 0);
    assert(universe_fat32_stat("/DOCS", &size, &attributes));
    assert((attributes & 0x10U) != 0);
    char listing[128] = {0};
    const int64_t listed =
        universe_fat32_list_directory("/", listing, sizeof(listing));
    assert(listed > 0 && listed < (int64_t)sizeof(listing));
    assert(listing[0] == 'R' && listing[1] == 'E');
    assert(listing[10] == '\n');
    assert(listing[11] == 'D' && listing[12] == 'O');
    assert(listing[13] == 'C' && listing[14] == 'S');
    assert(listing[15] == '/');
    assert(universe_fat32_list_directory("/DOCS", listing, sizeof(listing)) > 0);
    assert(listing[0] == 'N' && listing[1] == 'O' && listing[2] == 'T');
    assert(universe_fat32_list_directory(
        "/README.TXT", listing, sizeof(listing)) == -1);
    assert(universe_fat32_list_directory("/", listing, 1) == -1);
    assert(!universe_fat32_stat("/MISSING.TXT", &size, 0));
    assert(universe_fat32_stat("/EMPTY.TXT", &size, &attributes));
    assert(size == 0);
    assert(universe_fat32_read_file(
        "/EMPTY.TXT", 0, output, sizeof(output)) == 0);
    assert(!universe_fat32_stat("/BAD/NAME.TOO.LONG", &size, 0));

    assert(universe_fat32_read_file(
        "/README.TXT", 500, output, sizeof(output)) == sizeof(output));
    for (uint32_t i = 0; i < sizeof(output); ++i)
        assert(output[i] == (uint8_t)((500U + i) & 0xFFU));
    assert(universe_fat32_read_file(
        "/README.TXT", 700, output, sizeof(output)) == 0);
    assert(universe_fat32_read_file(
        "/README.TXT", 0, 0, 0) == 0);
    assert(universe_fat32_read_file(
        "/DOCS", 0, output, sizeof(output)) == -1);

    uint8_t nested[8] = {0};
    assert(universe_fat32_read_file(
        "/docs/notes.txt", 0, nested, sizeof(nested)) == 6);
    assert(nested[0] == 'n' && nested[5] == 'd');

    uint8_t corrupt[1025] = {0};
    const int64_t corrupt_read =
        universe_fat32_read_file("/LOOP.BIN", 0, corrupt, sizeof(corrupt));
    assert(corrupt_read >= 0 && corrupt_read < (int64_t)sizeof(corrupt));

    assert(universe_fat32_unmount());
    assert(!universe_fat32_is_mounted());
    assert(universe_fat32_read_file("/README.TXT", 0, output, 1) == -1);

    /* Reject a BPB whose sector size disagrees with the block device. */
    put_le16(volume_sector(0) + 11, 1024);
    assert(!universe_fat32_mount_partition(
        device_id, PARTITION_OFFSET, VOLUME_SECTORS));

    assert(universe_ramdisk_unregister(device_id));
    assert(universe_block_count() == 0);
    puts("UniverseOS FAT32 read-only filesystem tests: PASS");
    return 0;
}
