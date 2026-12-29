#include <stdint.h>
#include <stddef.h>

#include "gpt.h"

#define GPT_SIGNATURE "EFI PART"
#define GPT_HEADER_MIN_SIZE 92U
#define GPT_MAX_ENTRY_COUNT 128U
#define GPT_MAX_TABLE_BYTES (64U * 1024U)
#define GPT_SECTOR_MAX 4096U

typedef struct GptHeader {
    uint64_t current_lba;
    uint64_t backup_lba;
    uint64_t first_usable_lba;
    uint64_t last_usable_lba;
    uint64_t entries_lba;
    uint32_t entry_count;
    uint32_t entry_size;
    uint32_t entries_crc;
    uint32_t header_size;
    uint32_t header_crc;
} GptHeader;

static uint8_t sector_buffer[GPT_SECTOR_MAX];
static uint8_t header_copy[GPT_SECTOR_MAX];
static uint8_t table_buffer[GPT_MAX_TABLE_BYTES];
static UniverseGptPartition partitions[UNIVERSE_GPT_MAX_PARTITIONS];
static UniverseGptInfo scan_info;
static uint32_t partition_count;

static uint32_t read_u32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static uint64_t read_u64(const uint8_t *bytes) {
    return (uint64_t)read_u32(bytes) |
           ((uint64_t)read_u32(bytes + 4) << 32);
}

static int bytes_equal(const uint8_t *a, const uint8_t *b, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}

static int bytes_zero(const uint8_t *bytes, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        if (bytes[i] != 0)
            return 0;
    }
    return 1;
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length) {
    crc = ~crc;
    for (size_t i = 0; i < length; ++i) {
        crc ^= bytes[i];
        for (uint32_t bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
    }
    return ~crc;
}

static int read_header(uint32_t device_id, uint32_t sector_size,
                       uint64_t sector_count, uint64_t expected_lba,
                       uint64_t expected_backup, GptHeader *out) {
    if (!out || expected_lba >= sector_count ||
        !universe_block_read(device_id, expected_lba, 1, sector_buffer))
        return 0;

    if (!bytes_equal(sector_buffer, (const uint8_t *)GPT_SIGNATURE, 8))
        return 0;

    const uint32_t revision = read_u32(sector_buffer + 8);
    const uint32_t header_size = read_u32(sector_buffer + 12);
    const uint32_t header_crc = read_u32(sector_buffer + 16);
    if (revision < 0x00010000U || header_size < GPT_HEADER_MIN_SIZE ||
        header_size > sector_size)
        return 0;

    for (uint32_t i = 0; i < sector_size; ++i)
        header_copy[i] = sector_buffer[i];
    header_copy[16] = 0;
    header_copy[17] = 0;
    header_copy[18] = 0;
    header_copy[19] = 0;
    if (crc32_update(0, header_copy, header_size) != header_crc)
        return 0;

    out->header_size = header_size;
    out->header_crc = header_crc;
    out->current_lba = read_u64(sector_buffer + 24);
    out->backup_lba = read_u64(sector_buffer + 32);
    out->first_usable_lba = read_u64(sector_buffer + 40);
    out->last_usable_lba = read_u64(sector_buffer + 48);
    out->entries_lba = read_u64(sector_buffer + 72);
    out->entry_count = read_u32(sector_buffer + 80);
    out->entry_size = read_u32(sector_buffer + 84);
    out->entries_crc = read_u32(sector_buffer + 88);

    if (out->current_lba != expected_lba ||
        out->backup_lba != expected_backup ||
        out->backup_lba >= sector_count ||
        out->first_usable_lba < 2 ||
        out->first_usable_lba > out->last_usable_lba ||
        out->last_usable_lba >= sector_count - 1 ||
        out->entry_count == 0 ||
        out->entry_count > GPT_MAX_ENTRY_COUNT ||
        out->entry_size < 128U ||
        out->entry_size > 4096U ||
        (out->entry_size & 7U) != 0)
        return 0;

    const uint64_t table_bytes =
        (uint64_t)out->entry_count * (uint64_t)out->entry_size;
    if (table_bytes == 0 || table_bytes > GPT_MAX_TABLE_BYTES)
        return 0;

    const uint64_t table_sectors =
        (table_bytes + sector_size - 1U) / sector_size;
    if (out->entries_lba >= sector_count ||
        table_sectors > sector_count - out->entries_lba)
        return 0;

    const uint64_t table_end = out->entries_lba + table_sectors;
    if ((expected_lba >= out->entries_lba && expected_lba < table_end) ||
        (expected_backup >= out->entries_lba && expected_backup < table_end))
        return 0;

    /* The GPT entry array must not overlap the usable partition LBA range. */
    if (out->entries_lba <= out->last_usable_lba &&
        table_end > out->first_usable_lba)
        return 0;

    return 1;
}

static int parse_table(uint32_t device_id, uint32_t sector_size,
                       uint64_t sector_count, const GptHeader *header,
                       UniverseGptInfo *info_out) {
    const uint64_t table_bytes =
        (uint64_t)header->entry_count * (uint64_t)header->entry_size;
    const uint32_t table_sectors =
        (uint32_t)((table_bytes + sector_size - 1U) / sector_size);

    if (!universe_block_read(device_id, header->entries_lba,
                             table_sectors, table_buffer))
        return 0;
    if (crc32_update(0, table_buffer, (size_t)table_bytes) !=
        header->entries_crc)
        return 0;

    UniverseGptPartition found[UNIVERSE_GPT_MAX_PARTITIONS];
    uint32_t found_count = 0;

    for (uint32_t i = 0; i < header->entry_count; ++i) {
        const uint8_t *entry =
            table_buffer + ((size_t)i * header->entry_size);
        const uint8_t *type_guid = entry;
        const uint8_t *unique_guid = entry + 16;

        if (bytes_zero(type_guid, 16))
            continue;
        if (bytes_zero(unique_guid, 16))
            return 0;

        const uint64_t first_lba = read_u64(entry + 32);
        const uint64_t last_lba = read_u64(entry + 40);
        if (first_lba < header->first_usable_lba ||
            first_lba > last_lba ||
            last_lba > header->last_usable_lba ||
            last_lba >= sector_count)
            return 0;

        for (uint32_t previous = 0; previous < found_count; ++previous) {
            if (bytes_equal(unique_guid, found[previous].unique_guid, 16))
                return 0;
            if (first_lba <= found[previous].last_lba &&
                last_lba >= found[previous].first_lba)
                return 0;
        }

        if (found_count >= UNIVERSE_GPT_MAX_PARTITIONS)
            return 0;

        UniverseGptPartition *partition = &found[found_count++];
        for (uint32_t j = 0; j < 16; ++j) {
            partition->type_guid[j] = type_guid[j];
            partition->unique_guid[j] = unique_guid[j];
        }
        partition->first_lba = first_lba;
        partition->last_lba = last_lba;
        partition->attributes = read_u64(entry + 48);
        for (uint32_t j = 0; j <= UNIVERSE_GPT_NAME_MAX; ++j)
            partition->name[j] = '\\0';

        for (uint32_t j = 0; j < UNIVERSE_GPT_NAME_MAX; ++j) {
            const uint16_t character =
                (uint16_t)entry[56U + (j * 2U)] |
                ((uint16_t)entry[57U + (j * 2U)] << 8);
            if (character == 0) {
                partition->name[j] = '\0';
                break;
            }
            partition->name[j] =
                character <= 0x7FU ? (char)character : '?';
            partition->name[j + 1U] = '\0';
        }
    }

    for (uint32_t i = 0; i < found_count; ++i)
        partitions[i] = found[i];
    partition_count = found_count;

    info_out->device_id = device_id;
    info_out->sector_size = sector_size;
    info_out->partition_count = found_count;
    info_out->current_header_lba = header->current_lba;
    info_out->backup_header_lba = header->backup_lba;
    info_out->first_usable_lba = header->first_usable_lba;
    info_out->last_usable_lba = header->last_usable_lba;
    info_out->used_backup_header = (uint8_t)(header->current_lba == sector_count - 1U);
    return 1;
}

int universe_gpt_scan(uint32_t device_id) {
    partition_count = 0;
    scan_info.device_id = 0;

    UniverseBlockDeviceInfo device;
    if (!universe_block_get_info(device_id, &device) ||
        device.sector_count < 3 ||
        device.sector_size < 512U || device.sector_size > GPT_SECTOR_MAX)
        return 0;

    GptHeader header;
    const uint64_t backup_lba = device.sector_count - 1U;

    if (read_header(device_id, device.sector_size, device.sector_count,
                    1, backup_lba, &header) &&
        parse_table(device_id, device.sector_size, device.sector_count,
                    &header, &scan_info))
        return 1;

    partition_count = 0;
    scan_info.device_id = 0;

    if (read_header(device_id, device.sector_size, device.sector_count,
                    backup_lba, 1, &header) &&
        parse_table(device_id, device.sector_size, device.sector_count,
                    &header, &scan_info))
        return 1;

    partition_count = 0;
    scan_info.device_id = 0;
    return 0;
}

uint32_t universe_gpt_count(void) {
    return partition_count;
}

int universe_gpt_get(uint32_t index, UniverseGptPartition *partition_out) {
    if (!partition_out || index >= partition_count)
        return 0;
    *partition_out = partitions[index];
    return 1;
}

int universe_gpt_get_info(UniverseGptInfo *info_out) {
    if (!info_out || scan_info.device_id == 0)
        return 0;
    *info_out = scan_info;
    return 1;
}
