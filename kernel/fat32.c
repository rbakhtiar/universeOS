#include <stdint.h>
#include <stddef.h>

#include "block.h"
#include "fat32.h"

#define FAT32_MAX_SECTOR_SIZE 4096U
#define FAT32_MIN_CLUSTER_COUNT 65525ULL
#define FAT32_MAX_CLUSTERS 0x0FFFFFEEU
#define FAT32_EOC_MIN 0x0FFFFFF8U
#define FAT32_BAD_CLUSTER 0x0FFFFFF7U
#define FAT32_RESERVED_MIN 0x0FFFFFF0U
#define FAT32_ATTR_DIRECTORY 0x10U
#define FAT32_ATTR_VOLUME_ID 0x08U
#define FAT32_ATTR_LONG_NAME 0x0FU

typedef struct Fat32Volume {
    uint32_t device_id;
    uint32_t sector_size;
    uint32_t sectors_per_cluster;
    uint32_t reserved_sectors;
    uint32_t fat_count;
    uint32_t active_fat;
    uint32_t fat_size_sectors;
    uint32_t root_cluster;
    uint64_t volume_start_lba;
    uint64_t volume_sector_count;
    uint64_t first_data_sector;
    uint64_t cluster_count;
    uint32_t max_cluster;
    uint8_t active;
} Fat32Volume;

typedef struct Fat32DirEntry {
    uint32_t cluster;
    uint32_t size;
    uint8_t attributes;
} Fat32DirEntry;

typedef struct Fat32ClusterIterator {
    uint32_t current;
    uint32_t slow;
    uint32_t fast;
} Fat32ClusterIterator;

static Fat32Volume volume;
static uint8_t sector_buffer[FAT32_MAX_SECTOR_SIZE]
    __attribute__((aligned(16)));

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int power_of_two(uint32_t value) {
    return value != 0 && (value & (value - 1U)) == 0;
}

static int valid_cluster(uint32_t cluster) {
    return cluster >= 2U && cluster <= volume.max_cluster;
}

static int read_volume_sector(uint64_t lba, void *buffer) {
    if (!volume.active || !buffer || lba >= volume.volume_sector_count ||
        lba > UINT64_MAX - volume.volume_start_lba)
        return 0;
    return universe_block_read(volume.device_id,
        volume.volume_start_lba + lba, 1, buffer);
}

/* Returns 1 for a next cluster, 0 for end-of-chain, and -1 for corruption/I/O. */
static int next_cluster(uint32_t cluster, uint32_t *next_out) {
    if (!valid_cluster(cluster) || !next_out)
        return -1;

    const uint64_t fat_byte_offset = (uint64_t)cluster * 4ULL;
    const uint64_t fat_sector_index = fat_byte_offset / volume.sector_size;
    const uint32_t entry_offset =
        (uint32_t)(fat_byte_offset % volume.sector_size);
    if (fat_sector_index >= volume.fat_size_sectors)
        return -1;

    const uint64_t fat_start = volume.reserved_sectors +
        (uint64_t)volume.active_fat * volume.fat_size_sectors;
    if (!read_volume_sector(fat_start + fat_sector_index, sector_buffer))
        return -1;

    const uint32_t value =
        read_le32(sector_buffer + entry_offset) & 0x0FFFFFFFU;
    if (value >= FAT32_EOC_MIN) {
        *next_out = 0;
        return 0;
    }
    if (value == 0 || value == 1 || value == FAT32_BAD_CLUSTER ||
        value >= FAT32_RESERVED_MIN || !valid_cluster(value))
        return -1;

    *next_out = value;
    return 1;
}

static int iterator_init(Fat32ClusterIterator *iterator, uint32_t start) {
    if (!iterator || !valid_cluster(start))
        return 0;
    iterator->current = start;
    iterator->slow = start;
    iterator->fast = start;
    return 1;
}

/* Floyd cycle detection prevents malformed FAT chains from looping forever. */
static int iterator_next(Fat32ClusterIterator *iterator) {
    if (!iterator || !valid_cluster(iterator->current))
        return -1;

    uint32_t current_next = 0;
    const int current_status =
        next_cluster(iterator->current, &current_next);
    if (current_status <= 0)
        return current_status;

    uint32_t slow_next = 0;
    if (iterator->slow != 0) {
        const int status = next_cluster(iterator->slow, &slow_next);
        if (status < 0)
            return -1;
    }

    uint32_t fast_next = 0;
    if (iterator->fast != 0) {
        int status = next_cluster(iterator->fast, &fast_next);
        if (status < 0)
            return -1;
        if (status > 0) {
            uint32_t fast_twice = 0;
            status = next_cluster(fast_next, &fast_twice);
            if (status < 0)
                return -1;
            fast_next = status > 0 ? fast_twice : 0;
        }
    }

    iterator->current = current_next;
    iterator->slow = slow_next;
    iterator->fast = fast_next;

    if (iterator->slow != 0 && iterator->fast != 0 &&
        iterator->slow == iterator->fast)
        return -1;
    return 1;
}

static int short_name_character(uint8_t c) {
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        return 1;
    switch (c) {
        case '$': case '%': case 0x27: case '-': case '_':
        case '@': case '~': case '`': case '!': case '(':
        case ')': case '{': case '}': case '^': case '#':
        case '&':
            return 1;
        default:
            return 0;
    }
}

static int make_short_name(const char *component, size_t length,
                           uint8_t output[11]) {
    if (!component || !output || length == 0 ||
        length > 12U)
        return 0;

    size_t dot = length;
    for (size_t i = 0; i < length; ++i) {
        if (component[i] == '.') {
            if (dot != length)
                return 0;
            dot = i;
        }
    }

    const size_t base_length = dot;
    const size_t extension_length =
        dot == length ? 0 : length - dot - 1U;
    if (base_length == 0 || base_length > 8U ||
        extension_length > 3U || (dot != length && extension_length == 0))
        return 0;

    for (uint32_t i = 0; i < 11; ++i)
        output[i] = ' ';

    for (size_t i = 0; i < base_length; ++i) {
        uint8_t c = (uint8_t)component[i];
        if (c >= 'a' && c <= 'z')
            c = (uint8_t)(c - 'a' + 'A');
        if (!short_name_character(c))
            return 0;
        output[i] = c;
    }

    for (size_t i = 0; i < extension_length; ++i) {
        uint8_t c = (uint8_t)component[dot + 1U + i];
        if (c >= 'a' && c <= 'z')
            c = (uint8_t)(c - 'a' + 'A');
        if (!short_name_character(c))
            return 0;
        output[8U + i] = c;
    }
    return 1;
}

/* 1 = found, 0 = not found, -1 = malformed directory or I/O error. */
static int find_directory_entry(uint32_t directory_cluster,
                                const uint8_t short_name[11],
                                Fat32DirEntry *result) {
    Fat32ClusterIterator iterator;
    if (!iterator_init(&iterator, directory_cluster))
        return -1;

    for (uint64_t visited = 0; visited < volume.cluster_count; ++visited) {
        const uint64_t cluster_lba = volume.first_data_sector +
            (uint64_t)(iterator.current - 2U) *
                volume.sectors_per_cluster;

        for (uint32_t sector = 0;
             sector < volume.sectors_per_cluster; ++sector) {
            if (!read_volume_sector(cluster_lba + sector, sector_buffer))
                return -1;

            for (uint32_t offset = 0; offset < volume.sector_size;
                 offset += 32U) {
                const uint8_t *entry = sector_buffer + offset;
                if (entry[0] == 0)
                    return 0;
                if (entry[0] == 0xE5 || entry[11] == FAT32_ATTR_LONG_NAME ||
                    (entry[11] & FAT32_ATTR_VOLUME_ID))
                    continue;
                if (entry[0] == 0x05)
                    continue;

                uint32_t match = 1;
                for (uint32_t i = 0; i < 11; ++i)
                    if (entry[i] != short_name[i])
                        match = 0;
                if (!match)
                    continue;

                if (result) {
                    result->cluster =
                        ((uint32_t)read_le16(entry + 20) << 16) |
                        read_le16(entry + 26);
                    result->cluster &= 0x0FFFFFFFU;
                    result->size = read_le32(entry + 28);
                    result->attributes = entry[11];
                }
                return 1;
            }
        }

        const int next_status = iterator_next(&iterator);
        if (next_status == 0)
            return 0;
        if (next_status < 0)
            return -1;
    }
    return -1;
}

static int resolve_path(const char *path, Fat32DirEntry *result) {
    if (!volume.active || !path || path[0] != '/')
        return 0;

    size_t path_length = 0;
    while (path_length <= UNIVERSE_FAT32_MAX_PATH && path[path_length])
        ++path_length;
    if (path_length == 0 || path_length > UNIVERSE_FAT32_MAX_PATH)
        return 0;

    Fat32DirEntry current;
    current.cluster = volume.root_cluster;
    current.size = 0;
    current.attributes = FAT32_ATTR_DIRECTORY;

    size_t position = 1;
    while (position < path_length) {
        while (position < path_length && path[position] == '/')
            ++position;
        if (position >= path_length)
            break;

        const size_t start = position;
        while (position < path_length && path[position] != '/')
            ++position;
        const size_t component_length = position - start;

        uint8_t short_name[11];
        if (!make_short_name(path + start, component_length, short_name))
            return 0;

        Fat32DirEntry next;
        const int found = find_directory_entry(
            current.cluster, short_name, &next);
        if (found != 1)
            return 0;

        size_t remaining = position;
        while (remaining < path_length && path[remaining] == '/')
            ++remaining;
        const int is_directory =
            (next.attributes & FAT32_ATTR_DIRECTORY) != 0;
        if ((remaining < path_length || remaining != position) &&
            !is_directory)
            return 0;
        if (is_directory) {
            if (!valid_cluster(next.cluster))
                return 0;
        } else if (next.size != 0 && !valid_cluster(next.cluster)) {
            return 0;
        }

        current = next;
        position = remaining;
    }

    if (result)
        *result = current;
    return 1;
}

int universe_fat32_mount_partition(uint32_t device_id, uint64_t first_lba,
                                   uint64_t sector_count) {
    if (volume.active || device_id == 0 || sector_count == 0)
        return 0;

    UniverseBlockDeviceInfo info = {0};
    if (!universe_block_get_info(device_id, &info) ||
        first_lba > info.sector_count ||
        sector_count > info.sector_count - first_lba ||
        info.sector_size < 512U ||
        info.sector_size > FAT32_MAX_SECTOR_SIZE)
        return 0;

    volume.device_id = device_id;
    volume.sector_size = info.sector_size;
    volume.volume_start_lba = first_lba;
    volume.volume_sector_count = sector_count;
    volume.active = 1;

    if (!read_volume_sector(0, sector_buffer)) {
        volume.active = 0;
        return 0;
    }

    const uint8_t *bpb = sector_buffer;
    const uint32_t bytes_per_sector = read_le16(bpb + 11);
    const uint32_t sectors_per_cluster = bpb[13];
    const uint32_t reserved_sectors = read_le16(bpb + 14);
    const uint32_t fat_count = bpb[16];
    const uint32_t root_entries = read_le16(bpb + 17);
    const uint32_t total16 = read_le16(bpb + 19);
    const uint32_t fat16_size = read_le16(bpb + 22);
    const uint32_t total_sectors = read_le32(bpb + 32);
    const uint32_t fat_size = read_le32(bpb + 36);
    const uint16_t ext_flags = read_le16(bpb + 40);
    const uint16_t fs_version = read_le16(bpb + 42);
    const uint32_t root_cluster = read_le32(bpb + 44) & 0x0FFFFFFFU;

    if (bpb[510] != 0x55 || bpb[511] != 0xAA ||
        bytes_per_sector != info.sector_size ||
        !power_of_two(sectors_per_cluster) || sectors_per_cluster > 128U ||
        reserved_sectors == 0 || (fat_count != 1 && fat_count != 2) ||
        root_entries != 0 || total16 != 0 || fat16_size != 0 ||
        total_sectors == 0 || total_sectors > sector_count ||
        fat_size == 0 || fs_version != 0 ||
        (ext_flags & 0xFF70U) != 0) {
        volume.active = 0;
        return 0;
    }

    const uint32_t active_fat =
        (ext_flags & 0x0080U) ? (ext_flags & 0x000FU) : 0U;
    if (active_fat >= fat_count) {
        volume.active = 0;
        return 0;
    }

    const uint64_t fat_region = (uint64_t)fat_count * fat_size;
    const uint64_t first_data = (uint64_t)reserved_sectors + fat_region;
    if (first_data >= total_sectors) {
        volume.active = 0;
        return 0;
    }

    const uint64_t cluster_count =
        (total_sectors - first_data) / sectors_per_cluster;
    if (cluster_count < FAT32_MIN_CLUSTER_COUNT ||
        cluster_count > FAT32_MAX_CLUSTERS ||
        root_cluster < 2U || root_cluster > cluster_count + 1U ||
        ((cluster_count + 2ULL) * 4ULL) >
            (uint64_t)fat_size * bytes_per_sector) {
        volume.active = 0;
        return 0;
    }

    volume.sectors_per_cluster = sectors_per_cluster;
    volume.reserved_sectors = reserved_sectors;
    volume.fat_count = fat_count;
    volume.active_fat = active_fat;
    volume.fat_size_sectors = fat_size;
    volume.root_cluster = root_cluster;
    volume.volume_sector_count = total_sectors;
    volume.first_data_sector = first_data;
    volume.cluster_count = cluster_count;
    volume.max_cluster = (uint32_t)(cluster_count + 1ULL);
    return 1;
}

int universe_fat32_mount(uint32_t device_id) {
    UniverseBlockDeviceInfo info = {0};
    if (!universe_block_get_info(device_id, &info))
        return 0;
    return universe_fat32_mount_partition(
        device_id, 0, info.sector_count);
}

int universe_fat32_unmount(void) {
    if (!volume.active)
        return 0;
    volume.active = 0;
    return 1;
}

int universe_fat32_is_mounted(void) {
    return volume.active != 0;
}

int universe_fat32_get_info(UniverseFat32Info *info_out) {
    if (!volume.active || !info_out)
        return 0;
    info_out->device_id = volume.device_id;
    info_out->sector_size = volume.sector_size;
    info_out->sectors_per_cluster = volume.sectors_per_cluster;
    info_out->active_fat = volume.active_fat;
    info_out->root_cluster = volume.root_cluster;
    info_out->volume_start_lba = volume.volume_start_lba;
    info_out->volume_sector_count = volume.volume_sector_count;
    info_out->cluster_count = volume.cluster_count;
    info_out->read_only = 1;
    return 1;
}

int universe_fat32_stat(const char *path, uint64_t *size_out,
                        uint8_t *attributes_out) {
    if (!path || !size_out)
        return 0;
    Fat32DirEntry entry;
    if (!resolve_path(path, &entry))
        return 0;
    *size_out = entry.size;
    if (attributes_out)
        *attributes_out = entry.attributes;
    return 1;
}


static void append_listing_character(char *buffer, uint64_t capacity,
                                     uint64_t *position, char value) {
    if (!buffer || !position || capacity == 0 ||
        *position >= capacity - 1U)
        return;
    buffer[(*position)++] = value;
    buffer[*position] = '\0';
}

static int append_entry_name(const uint8_t *entry, char *buffer,
                             uint64_t capacity, uint64_t *position) {
    if (!entry || !buffer || !position || capacity == 0)
        return 0;
    uint32_t base_length = 8U;
    while (base_length > 0 && entry[base_length - 1U] == ' ')
        --base_length;
    uint32_t extension_length = 3U;
    while (extension_length > 0 &&
           entry[8U + extension_length - 1U] == ' ')
        --extension_length;
    if (base_length == 0)
        return 0;

    for (uint32_t i = 0; i < base_length; ++i) {
        const uint8_t ch = entry[i];
        append_listing_character(buffer, capacity, position,
            (ch >= 0x20U && ch <= 0x7EU) ? (char)ch : '?');
    }
    if (extension_length != 0) {
        append_listing_character(buffer, capacity, position, '.');
        for (uint32_t i = 0; i < extension_length; ++i) {
            const uint8_t ch = entry[8U + i];
            append_listing_character(buffer, capacity, position,
                (ch >= 0x20U && ch <= 0x7EU) ? (char)ch : '?');
        }
    }
    if (entry[11] & FAT32_ATTR_DIRECTORY)
        append_listing_character(buffer, capacity, position, '/');
    return 1;
}

int64_t universe_fat32_list_directory(const char *path, char *buffer,
                                      uint64_t capacity) {
    if (!buffer || capacity == 0)
        return -1;
    buffer[0] = '\0';

    Fat32DirEntry directory;
    if (!resolve_path(path, &directory) ||
        !(directory.attributes & FAT32_ATTR_DIRECTORY) ||
        !valid_cluster(directory.cluster))
        return -1;

    Fat32ClusterIterator iterator;
    if (!iterator_init(&iterator, directory.cluster))
        return -1;

    uint64_t position = 0;
    for (uint64_t visited = 0; visited < volume.cluster_count; ++visited) {
        const uint64_t cluster_lba = volume.first_data_sector +
            (uint64_t)(iterator.current - 2U) *
                volume.sectors_per_cluster;
        for (uint32_t sector = 0; sector < volume.sectors_per_cluster; ++sector) {
            if (!read_volume_sector(cluster_lba + sector, sector_buffer))
                return -1;
            for (uint32_t offset = 0; offset < volume.sector_size;
                 offset += 32U) {
                const uint8_t *entry = sector_buffer + offset;
                if (entry[0] == 0) {
                    buffer[position] = '\0';
                    return (int64_t)position;
                }
                if (entry[0] == 0xE5 || entry[0] == 0x05 ||
                    entry[0] == '.' ||
                    entry[11] == FAT32_ATTR_LONG_NAME ||
                    (entry[11] & FAT32_ATTR_VOLUME_ID))
                    continue;
                if (position != 0)
                    append_listing_character(buffer, capacity, &position, '\n');
                const uint64_t before = position;
                if (!append_entry_name(entry, buffer, capacity, &position) ||
                    position == before || position >= capacity - 1U) {
                    buffer[position] = '\0';
                    return -1;
                }
            }
        }
        const int status = iterator_next(&iterator);
        if (status == 0) {
            buffer[position] = '\0';
            return (int64_t)position;
        }
        if (status < 0)
            return -1;
    }
    return -1;
}

static int cluster_at(uint32_t start_cluster, uint64_t index,
                      uint32_t *cluster_out) {
    Fat32ClusterIterator iterator;
    if (!cluster_out || !iterator_init(&iterator, start_cluster))
        return 0;
    for (uint64_t i = 0; i < index; ++i) {
        const int status = iterator_next(&iterator);
        if (status != 1)
            return 0;
    }
    *cluster_out = iterator.current;
    return 1;
}

int64_t universe_fat32_read_file(const char *path, uint64_t offset,
                                 void *buffer, uint64_t length) {
    if ((!buffer && length != 0) || !path || !volume.active)
        return -1;

    Fat32DirEntry entry;
    if (!resolve_path(path, &entry) ||
        (entry.attributes & FAT32_ATTR_DIRECTORY))
        return -1;

    if (length == 0 || offset >= entry.size)
        return 0;
    if (!valid_cluster(entry.cluster))
        return -1;

    uint64_t remaining = (uint64_t)entry.size - offset;
    if (remaining > length)
        remaining = length;
    if (remaining > 0x7FFFFFFFFFFFFFFFULL)
        remaining = 0x7FFFFFFFFFFFFFFFULL;

    const uint64_t cluster_bytes =
        (uint64_t)volume.sector_size * volume.sectors_per_cluster;
    uint64_t cluster_index = offset / cluster_bytes;
    uint64_t cluster_offset = offset % cluster_bytes;
    uint32_t current_cluster = 0;
    if (!cluster_at(entry.cluster, cluster_index, &current_cluster))
        return -1;
    Fat32ClusterIterator file_iterator;
    if (!iterator_init(&file_iterator, current_cluster))
        return -1;

    uint64_t copied = 0;
    while (copied < remaining) {
        const uint32_t sector_in_cluster =
            (uint32_t)(cluster_offset / volume.sector_size);
        const uint32_t sector_offset =
            (uint32_t)(cluster_offset % volume.sector_size);
        const uint64_t data_lba = volume.first_data_sector +
            (uint64_t)(current_cluster - 2U) *
                volume.sectors_per_cluster + sector_in_cluster;
        if (!read_volume_sector(data_lba, sector_buffer))
            return copied ? (int64_t)copied : -1;

        uint64_t chunk = volume.sector_size - sector_offset;
        const uint64_t cluster_remaining = cluster_bytes - cluster_offset;
        if (chunk > cluster_remaining)
            chunk = cluster_remaining;
        if (chunk > remaining - copied)
            chunk = remaining - copied;

        uint8_t *destination = (uint8_t *)buffer;
        for (uint64_t i = 0; i < chunk; ++i)
            destination[copied + i] = sector_buffer[sector_offset + i];
        copied += chunk;
        cluster_offset += chunk;

        if (cluster_offset == cluster_bytes && copied < remaining) {
            const int status = iterator_next(&file_iterator);
            if (status != 1)
                return copied ? (int64_t)copied : -1;
            current_cluster = file_iterator.current;
            cluster_offset = 0;
        }
    }

    return (int64_t)copied;
}
