#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "block.h"
#include "ramdisk.h"

#define SECTOR_SIZE 512U
#define SECTOR_COUNT 8U

static uint8_t writable_disk[SECTOR_SIZE * SECTOR_COUNT];
static uint8_t readonly_disk[SECTOR_SIZE * SECTOR_COUNT];
static uint8_t extra_disk_a[SECTOR_SIZE];
static uint8_t extra_disk_b[SECTOR_SIZE];
static uint8_t input[SECTOR_SIZE * 2U];
static uint8_t output[SECTOR_SIZE * 2U];

static void fill_pattern(uint8_t *buffer, uint32_t length, uint8_t seed) {
    for (uint32_t i = 0; i < length; ++i)
        buffer[i] = (uint8_t)(i * 17U + seed);
}

int main(void) {
    assert(universe_block_init());
    uint32_t writable_id = 0;
    uint32_t readonly_id = 0;
    uint32_t extra_id_a = 0;
    uint32_t extra_id_b = 0;
    uint32_t rejected_id = 0;

    assert(!universe_ramdisk_register("null", 0, sizeof(writable_disk),
                                      SECTOR_SIZE, 0, &writable_id));
    assert(!universe_ramdisk_register("bad-size", writable_disk,
                                      sizeof(writable_disk) - 1U,
                                      SECTOR_SIZE, 0, &writable_id));
    assert(!universe_ramdisk_register("bad-sector", writable_disk,
                                      sizeof(writable_disk), 768, 0,
                                      &writable_id));
    assert(!universe_ramdisk_register("bad-mode", writable_disk,
                                      sizeof(writable_disk), SECTOR_SIZE, 2,
                                      &writable_id));
    assert(!universe_ramdisk_register("no-id", writable_disk,
                                      sizeof(writable_disk), SECTOR_SIZE, 0,
                                      0));

    fill_pattern(input, sizeof(input), 0x31);
    assert(universe_ramdisk_register("rd0", writable_disk,
                                     sizeof(writable_disk), SECTOR_SIZE, 0,
                                     &writable_id));
    assert(writable_id != 0);
    assert(universe_ramdisk_count() == 1);

    UniverseBlockDeviceInfo info = {0};
    assert(universe_block_get_info(writable_id, &info));
    assert(info.read_only == 0);
    assert(info.sector_size == SECTOR_SIZE);
    assert(info.sector_count == SECTOR_COUNT);

    assert(universe_block_write(writable_id, 2, 2, input));
    assert(universe_block_read(writable_id, 2, 2, output));
    for (uint32_t i = 0; i < sizeof(input); ++i)
        assert(input[i] == output[i]);

    assert(!universe_block_read(writable_id, SECTOR_COUNT - 1, 2, output));
    assert(!universe_block_write(writable_id, SECTOR_COUNT, 1, input));
    assert(!universe_ramdisk_unregister(0));
    assert(!universe_ramdisk_unregister(writable_id + 999));

    fill_pattern(readonly_disk, sizeof(readonly_disk), 0x72);
    assert(universe_ramdisk_register("rd-ro", readonly_disk,
                                     sizeof(readonly_disk), SECTOR_SIZE, 1,
                                     &readonly_id));
    assert(universe_block_get_info(readonly_id, &info));
    assert(info.read_only == 1);

    assert(universe_block_read(readonly_id, 0, 2, output));
    for (uint32_t i = 0; i < sizeof(output); ++i)
        assert(output[i] == readonly_disk[i]);
    assert(!universe_block_write(readonly_id, 0, 1, input));
    assert(universe_ramdisk_count() == 2);

    assert(universe_ramdisk_register("rd2", extra_disk_a, sizeof(extra_disk_a),
                                     SECTOR_SIZE, 0, &extra_id_a));
    assert(universe_ramdisk_register("rd3", extra_disk_b, sizeof(extra_disk_b),
                                     SECTOR_SIZE, 0, &extra_id_b));
    assert(!universe_ramdisk_register("rd4", extra_disk_b, sizeof(extra_disk_b),
                                      SECTOR_SIZE, 0, &rejected_id));
    assert(universe_ramdisk_count() == UNIVERSE_RAMDISK_MAX_DEVICES);

    assert(universe_ramdisk_unregister(extra_id_a));
    assert(universe_ramdisk_unregister(extra_id_b));
    assert(universe_ramdisk_unregister(readonly_id));
    assert(universe_ramdisk_unregister(writable_id));
    assert(!universe_ramdisk_unregister(writable_id));
    assert(universe_ramdisk_count() == 0);
    assert(universe_block_count() == 0);
    assert(!universe_block_read(writable_id, 0, 1, output));

    puts("UniverseOS RAM-disk tests: PASS");
    return 0;
}
