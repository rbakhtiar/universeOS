#include <stdint.h>
#include <stddef.h>

#include "block.h"
#include "ramdisk.h"

typedef struct RamDiskSlot {
    void *memory;
    uint64_t byte_size;
    uint64_t sector_count;
    uint32_t sector_size;
    uint32_t device_id;
    uint8_t read_only;
    uint8_t active;
} RamDiskSlot;

static RamDiskSlot ram_disks[UNIVERSE_RAMDISK_MAX_DEVICES];

static void copy_bytes(uint8_t *destination, const uint8_t *source,
                       uint64_t length) {
    for (uint64_t i = 0; i < length; ++i)
        destination[i] = source[i];
}

static int read_sectors(void *context, uint64_t lba, uint32_t count,
                        void *buffer) {
    RamDiskSlot *disk = (RamDiskSlot *)context;
    if (!disk || !disk->active || !buffer ||
        lba > disk->sector_count ||
        (uint64_t)count > disk->sector_count - lba)
        return 0;

    const uint64_t offset = lba * disk->sector_size;
    const uint64_t length = (uint64_t)count * disk->sector_size;
    copy_bytes((uint8_t *)buffer, (const uint8_t *)disk->memory + offset,
               length);
    return 1;
}

static int write_sectors(void *context, uint64_t lba, uint32_t count,
                         const void *buffer) {
    RamDiskSlot *disk = (RamDiskSlot *)context;
    if (!disk || !disk->active || disk->read_only || !buffer ||
        lba > disk->sector_count ||
        (uint64_t)count > disk->sector_count - lba)
        return 0;

    const uint64_t offset = lba * disk->sector_size;
    const uint64_t length = (uint64_t)count * disk->sector_size;
    copy_bytes((uint8_t *)disk->memory + offset, (const uint8_t *)buffer,
               length);
    return 1;
}

int universe_ramdisk_register(const char *name, void *memory,
                              uint64_t byte_size, uint32_t sector_size,
                              int read_only, uint32_t *device_id_out) {
    if (!memory || !device_id_out || byte_size == 0 || sector_size < 512U ||
        sector_size > 4096U ||
        (sector_size & (sector_size - 1U)) != 0 ||
        byte_size % sector_size != 0 ||
        (uintptr_t)memory > UINTPTR_MAX - (uintptr_t)byte_size ||
        (read_only != 0 && read_only != 1))
        return 0;

    const uint64_t sectors = byte_size / sector_size;
    if (sectors == 0)
        return 0;

    RamDiskSlot *slot = 0;
    for (uint32_t i = 0; i < UNIVERSE_RAMDISK_MAX_DEVICES; ++i) {
        if (ram_disks[i].active)
            continue;
        slot = &ram_disks[i];
        break;
    }
    if (!slot)
        return 0;

    slot->memory = memory;
    slot->byte_size = byte_size;
    slot->sector_count = sectors;
    slot->sector_size = sector_size;
    slot->device_id = 0;
    slot->read_only = (uint8_t)read_only;
    slot->active = 1;

    const UniverseBlockDeviceOps operations = {
        .read = read_sectors,
        .write = read_only ? 0 : write_sectors,
        .flush = 0,
        .flags = read_only ? UNIVERSE_BLOCK_FLAG_READ_ONLY : 0U
    };
    uint32_t id = 0;
    if (!universe_block_register(name, sector_size, sectors,
                                 &operations, slot, &id)) {
        slot->active = 0;
        slot->memory = 0;
        slot->byte_size = 0;
        slot->sector_count = 0;
        slot->sector_size = 0;
        slot->device_id = 0;
        slot->read_only = 0;
        return 0;
    }

    slot->device_id = id;
    *device_id_out = id;
    return 1;
}

int universe_ramdisk_unregister(uint32_t device_id) {
    if (device_id == 0)
        return 0;

    for (uint32_t i = 0; i < UNIVERSE_RAMDISK_MAX_DEVICES; ++i) {
        RamDiskSlot *slot = &ram_disks[i];
        if (!slot->active || slot->device_id != device_id)
            continue;

        if (!universe_block_unregister(device_id))
            return 0;

        slot->active = 0;
        slot->memory = 0;
        slot->byte_size = 0;
        slot->sector_count = 0;
        slot->sector_size = 0;
        slot->device_id = 0;
        slot->read_only = 0;
        return 1;
    }
    return 0;
}

uint32_t universe_ramdisk_count(void) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < UNIVERSE_RAMDISK_MAX_DEVICES; ++i)
        count += ram_disks[i].active ? 1U : 0U;
    return count;
}
