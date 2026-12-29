#include <stdint.h>
#include <stddef.h>

#include "block.h"

typedef struct UniverseBlockSlot {
    uint32_t id;
    char name[UNIVERSE_BLOCK_NAME_MAX + 1U];
    uint32_t sector_size;
    uint64_t sector_count;
    UniverseBlockDeviceOps operations;
    void *context;
    uint8_t active;
} UniverseBlockSlot;

static UniverseBlockSlot devices[UNIVERSE_BLOCK_MAX_DEVICES];
static uint32_t next_device_id = 1;
static int registry_ready = 0;

static size_t text_length(const char *text, size_t limit) {
    size_t length = 0;
    if (!text)
        return limit;
    while (length < limit && text[length])
        ++length;
    return length;
}

static int text_equal(const char *left, const char *right) {
    if (!left || !right)
        return 0;
    size_t i = 0;
    while (left[i] && right[i] && left[i] == right[i])
        ++i;
    return left[i] == '\0' && right[i] == '\0';
}

static int valid_name(const char *name) {
    const size_t length = text_length(name, UNIVERSE_BLOCK_NAME_MAX + 1U);
    if (length == 0 || length > UNIVERSE_BLOCK_NAME_MAX)
        return 0;

    for (size_t i = 0; i < length; ++i) {
        const unsigned char ch = (unsigned char)name[i];
        if (ch < 0x21U || ch > 0x7EU || ch == '/' || ch == '\\')
            return 0;
    }
    return 1;
}

static int valid_sector_size(uint32_t sector_size) {
    return sector_size >= 512U && sector_size <= 4096U &&
           (sector_size & (sector_size - 1U)) == 0;
}

static int find_device(uint32_t device_id) {
    if (!registry_ready || device_id == 0)
        return -1;
    for (uint32_t i = 0; i < UNIVERSE_BLOCK_MAX_DEVICES; ++i) {
        if (devices[i].active && devices[i].id == device_id)
            return (int)i;
    }
    return -1;
}

static uint32_t allocate_device_id(void) {
    /* At most eight IDs are live, so nine candidates guarantee a free ID. */
    for (uint32_t attempt = 0; attempt <= UNIVERSE_BLOCK_MAX_DEVICES; ++attempt) {
        const uint32_t candidate = next_device_id++;
        if (next_device_id == 0)
            next_device_id = 1;
        if (candidate != 0 && find_device(candidate) < 0)
            return candidate;
    }
    return 0;
}

int universe_block_init(void) {
    if (registry_ready)
        return 1;

    for (uint32_t i = 0; i < UNIVERSE_BLOCK_MAX_DEVICES; ++i) {
        devices[i].active = 0;
        devices[i].id = 0;
    }
    next_device_id = 1;
    registry_ready = 1;
    return 1;
}

int universe_block_register(const char *name, uint32_t sector_size,
                            uint64_t sector_count,
                            const UniverseBlockDeviceOps *operations,
                            void *context, uint32_t *device_id_out) {
    if (!registry_ready || !valid_name(name) || !valid_sector_size(sector_size) ||
        sector_count == 0 ||
        sector_count > UINT64_MAX / (uint64_t)sector_size ||
        !operations || !operations->read || !device_id_out ||
        (operations->flags & ~UNIVERSE_BLOCK_KNOWN_FLAGS) != 0)
        return 0;

    const int read_only =
        (operations->flags & UNIVERSE_BLOCK_FLAG_READ_ONLY) != 0;
    const int flush_required =
        (operations->flags & UNIVERSE_BLOCK_FLAG_FLUSH_REQUIRED) != 0;
    if ((!read_only && !operations->write) ||
        (flush_required && !operations->flush))
        return 0;

    int free_slot = -1;
    for (uint32_t i = 0; i < UNIVERSE_BLOCK_MAX_DEVICES; ++i) {
        if (!devices[i].active) {
            if (free_slot < 0)
                free_slot = (int)i;
            continue;
        }
        if (text_equal(devices[i].name, name))
            return 0;
    }

    if (free_slot < 0)
        return 0;

    const uint32_t id = allocate_device_id();
    if (id == 0)
        return 0;

    UniverseBlockSlot *slot = &devices[free_slot];
    const size_t length = text_length(name, UNIVERSE_BLOCK_NAME_MAX + 1U);
    for (size_t i = 0; i <= length; ++i)
        slot->name[i] = name[i];

    slot->id = id;
    slot->sector_size = sector_size;
    slot->sector_count = sector_count;
    slot->operations = *operations;
    slot->context = context;
    slot->active = 1;
    *device_id_out = id;
    return 1;
}

int universe_block_unregister(uint32_t device_id) {
    const int index = find_device(device_id);
    if (index < 0)
        return 0;

    UniverseBlockSlot *slot = &devices[index];
    slot->active = 0;
    slot->id = 0;
    slot->name[0] = '\0';
    slot->sector_size = 0;
    slot->sector_count = 0;
    slot->operations.read = 0;
    slot->operations.write = 0;
    slot->operations.flush = 0;
    slot->context = 0;
    return 1;
}

uint32_t universe_block_count(void) {
    if (!registry_ready)
        return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < UNIVERSE_BLOCK_MAX_DEVICES; ++i)
        count += devices[i].active ? 1U : 0U;
    return count;
}

int universe_block_get_info(uint32_t device_id,
                            UniverseBlockDeviceInfo *info_out) {
    const int index = find_device(device_id);
    if (index < 0 || !info_out)
        return 0;

    const UniverseBlockSlot *slot = &devices[index];
    info_out->device_id = slot->id;
    info_out->sector_size = slot->sector_size;
    info_out->sector_count = slot->sector_count;
    info_out->read_only = (slot->operations.flags & UNIVERSE_BLOCK_FLAG_READ_ONLY) ? 1U : 0U;
    info_out->flags = slot->operations.flags;
    for (size_t i = 0; i <= UNIVERSE_BLOCK_NAME_MAX; ++i)
        info_out->name[i] = slot->name[i];
    return 1;
}

static int valid_transfer(const UniverseBlockSlot *slot, uint64_t lba,
                          uint32_t sector_count, const void *buffer) {
    if (lba > slot->sector_count ||
        (uint64_t)sector_count > slot->sector_count - lba)
        return 0;
    if (sector_count != 0 && !buffer)
        return 0;
    if ((size_t)sector_count >
        ((size_t)-1) / (size_t)slot->sector_size)
        return 0;
    return 1;
}

int universe_block_read(uint32_t device_id, uint64_t lba,
                        uint32_t sector_count, void *buffer) {
    const int index = find_device(device_id);
    if (index < 0)
        return 0;
    const UniverseBlockSlot *slot = &devices[index];
    if (!valid_transfer(slot, lba, sector_count, buffer))
        return 0;
    if (sector_count == 0)
        return 1;
    return slot->operations.read(slot->context, lba, sector_count, buffer) != 0;
}

int universe_block_write(uint32_t device_id, uint64_t lba,
                         uint32_t sector_count, const void *buffer) {
    const int index = find_device(device_id);
    if (index < 0)
        return 0;
    const UniverseBlockSlot *slot = &devices[index];
    if (!slot->operations.write ||
        !valid_transfer(slot, lba, sector_count, buffer))
        return 0;
    if (sector_count == 0)
        return 1;
    return slot->operations.write(slot->context, lba, sector_count, buffer) != 0;
}

int universe_block_flush(uint32_t device_id) {
    const int index = find_device(device_id);
    if (index < 0)
        return 0;
    const UniverseBlockSlot *slot = &devices[index];
    if (slot->operations.flush)
        return slot->operations.flush(slot->context) != 0;
    return (slot->operations.flags &
            UNIVERSE_BLOCK_FLAG_FLUSH_REQUIRED) == 0;
}

#ifdef UNIVERSE_BLOCK_TEST
void universe_block_test_set_next_id(uint32_t id) {
    next_device_id = id == 0 ? 1U : id;
}
#endif
