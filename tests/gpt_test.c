#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "block.h"
#include "gpt.h"

#define DISK_SECTOR_SIZE 512U
#define DISK_SECTOR_COUNT 128U
#define GPT_ENTRY_COUNT 32U
#define GPT_ENTRY_SIZE 128U
#define GPT_TABLE_BYTES (GPT_ENTRY_COUNT * GPT_ENTRY_SIZE)
#define GPT_TABLE_SECTORS (GPT_TABLE_BYTES / DISK_SECTOR_SIZE)
#define PRIMARY_TABLE_LBA 2U
#define BACKUP_LBA (DISK_SECTOR_COUNT - 1U)
#define BACKUP_TABLE_LBA (BACKUP_LBA - GPT_TABLE_SECTORS)

typedef struct MockDisk {
    uint8_t bytes[DISK_SECTOR_COUNT * DISK_SECTOR_SIZE];
} MockDisk;

static MockDisk disk;

static uint32_t crc32(const uint8_t *bytes, size_t length) {
    uint32_t crc = 0xFFFFFFFFU;
    for (size_t i = 0; i < length; ++i) {
        crc ^= bytes[i];
        for (uint32_t bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
    }
    return ~crc;
}

static void put_u32(uint8_t *bytes, uint32_t value) {
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
}

static void put_u64(uint8_t *bytes, uint64_t value) {
    put_u32(bytes, (uint32_t)value);
    put_u32(bytes + 4, (uint32_t)(value >> 32));
}

static int mock_read(void *context, uint64_t lba, uint32_t count,
                     void *buffer) {
    MockDisk *source = (MockDisk *)context;
    if (!source || !buffer || lba > DISK_SECTOR_COUNT ||
        count > DISK_SECTOR_COUNT - lba)
        return 0;
    const uint64_t offset = lba * DISK_SECTOR_SIZE;
    const uint64_t length = (uint64_t)count * DISK_SECTOR_SIZE;
    uint8_t *out = (uint8_t *)buffer;
    for (uint64_t i = 0; i < length; ++i)
        out[i] = source->bytes[offset + i];
    return 1;
}

static void set_utf16_name(uint8_t *entry, const char *name) {
    for (uint32_t i = 0; name[i] && i < 36; ++i) {
        entry[56 + i * 2] = (uint8_t)name[i];
        entry[57 + i * 2] = 0;
    }
}

static void make_partition(uint8_t *entry, uint8_t unique_seed,
                           uint64_t first, uint64_t last,
                           const char *name) {
    entry[0] = 0x28; /* Non-zero type GUID. */
    entry[1] = 0x73;
    entry[16] = unique_seed;
    entry[17] = 0xA5;
    put_u64(entry + 32, first);
    put_u64(entry + 40, last);
    put_u64(entry + 48, 0);
    set_utf16_name(entry, name);
}

static void make_header(uint8_t *sector, uint64_t current_lba,
                        uint64_t backup_lba, uint64_t entries_lba,
                        uint32_t table_crc) {
    for (uint32_t i = 0; i < DISK_SECTOR_SIZE; ++i)
        sector[i] = 0;

    const uint8_t signature[8] = {'E','F','I',' ','P','A','R','T'};
    for (uint32_t i = 0; i < 8; ++i)
        sector[i] = signature[i];

    put_u32(sector + 8, 0x00010000U);
    put_u32(sector + 12, 92);
    put_u32(sector + 16, 0);
    put_u64(sector + 24, current_lba);
    put_u64(sector + 32, backup_lba);
    put_u64(sector + 40, 10);
    put_u64(sector + 48, BACKUP_TABLE_LBA - 1U);
    sector[56] = 0x77; /* Disk GUID need only be nonzero for these tests. */
    put_u64(sector + 72, entries_lba);
    put_u32(sector + 80, GPT_ENTRY_COUNT);
    put_u32(sector + 84, GPT_ENTRY_SIZE);
    put_u32(sector + 88, table_crc);
    put_u32(sector + 16, crc32(sector, 92));
}

static void build_valid_disk(void) {
    for (size_t i = 0; i < sizeof(disk.bytes); ++i)
        disk.bytes[i] = 0;

    uint8_t *primary_table =
        disk.bytes + (uint64_t)PRIMARY_TABLE_LBA * DISK_SECTOR_SIZE;
    uint8_t *backup_table =
        disk.bytes + (uint64_t)BACKUP_TABLE_LBA * DISK_SECTOR_SIZE;

    make_partition(primary_table, 1, 40, 50, "rootfs");
    make_partition(primary_table + GPT_ENTRY_SIZE, 2, 60, 70, "data");
    for (uint32_t i = 0; i < GPT_TABLE_BYTES; ++i)
        backup_table[i] = primary_table[i];

    const uint32_t table_crc = crc32(primary_table, GPT_TABLE_BYTES);
    make_header(disk.bytes + DISK_SECTOR_SIZE, 1, BACKUP_LBA,
                PRIMARY_TABLE_LBA, table_crc);
    make_header(disk.bytes + (uint64_t)BACKUP_LBA * DISK_SECTOR_SIZE,
                BACKUP_LBA, 1, BACKUP_TABLE_LBA, table_crc);
}

int main(void) {
    assert(universe_block_init());
    const UniverseBlockDeviceOps operations = {
        .read = mock_read,
        .write = 0,
        .flush = 0,
        .flags = UNIVERSE_BLOCK_FLAG_READ_ONLY
    };
    uint32_t device_id = 0;
    assert(universe_block_register("gpt-test", DISK_SECTOR_SIZE,
                                   DISK_SECTOR_COUNT, &operations, &disk,
                                   &device_id));

    build_valid_disk();
    assert(universe_gpt_scan(device_id));
    assert(universe_gpt_count() == 2);

    UniverseGptPartition partition = {0};
    assert(universe_gpt_get(0, &partition));
    assert(partition.first_lba == 40 && partition.last_lba == 50);
    assert(partition.name[0] == 'r' && partition.name[5] == 's');
    assert(universe_gpt_get(1, &partition));
    assert(partition.first_lba == 60 && partition.last_lba == 70);
    assert(partition.name[0] == 'd' && partition.name[3] == 'a');
    assert(!universe_gpt_get(2, &partition));
    assert(!universe_gpt_get(0, 0));

    UniverseGptInfo info = {0};
    assert(universe_gpt_get_info(&info));
    assert(info.device_id == device_id && info.partition_count == 2);
    assert(info.sector_size == DISK_SECTOR_SIZE);
    assert(info.used_backup_header == 0);
    assert(info.current_header_lba == 1 && info.backup_header_lba == BACKUP_LBA);

    /* A corrupt primary header must fall back to the valid backup header. */
    disk.bytes[DISK_SECTOR_SIZE + 16] ^= 0x01;
    assert(universe_gpt_scan(device_id));
    assert(universe_gpt_count() == 2);
    assert(universe_gpt_get_info(&info));
    assert(info.used_backup_header == 1);
    assert(info.current_header_lba == BACKUP_LBA);

    /* If both table copies have invalid CRCs, no partitions may leak through. */
    disk.bytes[(uint64_t)PRIMARY_TABLE_LBA * DISK_SECTOR_SIZE + 20] ^= 0x55;
    disk.bytes[(uint64_t)BACKUP_TABLE_LBA * DISK_SECTOR_SIZE + 20] ^= 0x55;
    assert(!universe_gpt_scan(device_id));
    assert(universe_gpt_count() == 0);
    assert(!universe_gpt_get_info(&info));

    /* Overlapping entries are rejected even when all CRCs are self-consistent. */
    build_valid_disk();
    uint8_t *table =
        disk.bytes + (uint64_t)PRIMARY_TABLE_LBA * DISK_SECTOR_SIZE;
    put_u64(table + GPT_ENTRY_SIZE + 32, 45);
    put_u64(table + GPT_ENTRY_SIZE + 40, 55);
    uint8_t *backup_table =
        disk.bytes + (uint64_t)BACKUP_TABLE_LBA * DISK_SECTOR_SIZE;
    for (uint32_t i = 0; i < GPT_TABLE_BYTES; ++i)
        backup_table[i] = table[i];

    const uint32_t overlap_crc = crc32(table, GPT_TABLE_BYTES);
    make_header(disk.bytes + DISK_SECTOR_SIZE, 1, BACKUP_LBA,
                PRIMARY_TABLE_LBA, overlap_crc);
    make_header(disk.bytes + (uint64_t)BACKUP_LBA * DISK_SECTOR_SIZE,
                BACKUP_LBA, 1, BACKUP_TABLE_LBA, overlap_crc);
    assert(!universe_gpt_scan(device_id));
    assert(universe_gpt_count() == 0);

    assert(universe_block_unregister(device_id));
    puts("UniverseOS GPT partition tests: PASS");
    return 0;
}
