#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "block.h"

#define TEST_SECTORS 16U
#define TEST_SECTOR_SIZE 512U

typedef struct MockDisk {
    uint8_t bytes[TEST_SECTORS * TEST_SECTOR_SIZE];
    uint32_t flushes;
    int fail_io;
} MockDisk;

static int mock_read(void *context, uint64_t lba, uint32_t count,
                     void *buffer) {
    MockDisk *disk = (MockDisk *)context;
    if (disk->fail_io || lba > TEST_SECTORS ||
        count > TEST_SECTORS - lba)
        return 0;
    uint8_t *out = (uint8_t *)buffer;
    const uint64_t bytes = (uint64_t)count * TEST_SECTOR_SIZE;
    const uint64_t offset = lba * TEST_SECTOR_SIZE;
    for (uint64_t i = 0; i < bytes; ++i)
        out[i] = disk->bytes[offset + i];
    return 1;
}

static int mock_write(void *context, uint64_t lba, uint32_t count,
                      const void *buffer) {
    MockDisk *disk = (MockDisk *)context;
    if (disk->fail_io || lba > TEST_SECTORS ||
        count > TEST_SECTORS - lba)
        return 0;
    const uint8_t *in = (const uint8_t *)buffer;
    const uint64_t bytes = (uint64_t)count * TEST_SECTOR_SIZE;
    const uint64_t offset = lba * TEST_SECTOR_SIZE;
    for (uint64_t i = 0; i < bytes; ++i)
        disk->bytes[offset + i] = in[i];
    return 1;
}

static int mock_flush(void *context) {
    MockDisk *disk = (MockDisk *)context;
    if (disk->fail_io)
        return 0;
    ++disk->flushes;
    return 1;
}

int main(void) {
    MockDisk disk = {0};
    const UniverseBlockDeviceOps operations = {
        .read = mock_read,
        .write = mock_write,
        .flush = mock_flush
    };

    uint32_t id = 0;
    assert(!universe_block_register("pre-init", TEST_SECTOR_SIZE, TEST_SECTORS,
                                    &operations, &disk, &id));
    assert(universe_block_init());
    assert(universe_block_init());
    assert(universe_block_count() == 0);

    assert(!universe_block_register("bad/entry", 512, TEST_SECTORS,
                                    &operations, &disk, &id));
    assert(!universe_block_register("disk0", 768, TEST_SECTORS,
                                    &operations, &disk, &id));
    assert(!universe_block_register("disk0", 512, 0,
                                    &operations, &disk, &id));
    assert(!universe_block_register("disk0", 512, UINT64_MAX,
                                    &operations, &disk, &id));
    assert(!universe_block_register("disk0", 512, TEST_SECTORS,
                                    0, &disk, &id));

    assert(universe_block_register("disk0", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &operations, &disk, &id));
    assert(id != 0);
    assert(universe_block_count() == 1);
    assert(!universe_block_register("disk0", 512, TEST_SECTORS,
                                    &operations, &disk, 0));
    assert(!universe_block_register("disk0", 512, TEST_SECTORS,
                                    &operations, &disk, &id));

    UniverseBlockDeviceInfo info = {0};
    assert(universe_block_get_info(id, &info));
    assert(info.device_id == id);
    assert(info.sector_size == TEST_SECTOR_SIZE);
    assert(info.sector_count == TEST_SECTORS);
    assert(info.name[0] == 'd' && info.name[4] == '0');

    uint8_t input[TEST_SECTOR_SIZE * 2U];
    uint8_t output[TEST_SECTOR_SIZE * 2U];
    for (uint32_t i = 0; i < sizeof(input); ++i)
        input[i] = (uint8_t)((i * 13U + 7U) & 0xFFU);

    assert(universe_block_write(id, 3, 2, input));
    assert(universe_block_read(id, 3, 2, output));
    for (uint32_t i = 0; i < sizeof(input); ++i)
        assert(input[i] == output[i]);

    assert(!universe_block_read(id, 15, 2, output));
    assert(!universe_block_write(id, 16, 1, input));
    assert(!universe_block_read(id, UINT64_MAX, 1, output));
    assert(!universe_block_read(id, 0, 1, 0));
    assert(!universe_block_write(id, 0, 1, 0));
    assert(universe_block_read(id, TEST_SECTORS, 0, 0));
    assert(universe_block_write(id, TEST_SECTORS, 0, 0));

    assert(universe_block_flush(id));
    assert(disk.flushes == 1);
    disk.fail_io = 1;
    assert(!universe_block_read(id, 0, 1, output));
    assert(!universe_block_write(id, 0, 1, input));
    assert(!universe_block_flush(id));
    disk.fail_io = 0;

    uint32_t invalid_id = 0;
    UniverseBlockDeviceOps invalid_operations = operations;
    invalid_operations.flags = UNIVERSE_BLOCK_FLAG_FLUSH_REQUIRED;
    invalid_operations.flush = 0;
    assert(!universe_block_register("needs-flush", TEST_SECTOR_SIZE, TEST_SECTORS,
                                    &invalid_operations, &disk, &invalid_id));
    invalid_operations = operations;
    invalid_operations.flags = 0x80000000U;
    assert(!universe_block_register("bad-flags", TEST_SECTOR_SIZE, TEST_SECTORS,
                                    &invalid_operations, &disk, &invalid_id));

    const UniverseBlockDeviceOps read_only_operations = {
        .read = mock_read,
        .write = 0,
        .flush = 0,
        .flags = UNIVERSE_BLOCK_FLAG_READ_ONLY
    };
    uint32_t read_only_id = 0;
    assert(universe_block_register("cdrom0", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &read_only_operations, &disk, &read_only_id));
    assert(universe_block_get_info(read_only_id, &info));
    assert(info.read_only == 1);
    assert(info.flags == UNIVERSE_BLOCK_FLAG_READ_ONLY);
    assert(universe_block_read(read_only_id, 3, 2, output));
    assert(!universe_block_write(read_only_id, 3, 2, input));
    assert(universe_block_flush(read_only_id)); /* No flush callback is a no-op. */
    assert(universe_block_unregister(read_only_id));

    /* ID allocation must skip live IDs even when the counter wraps. */
    uint32_t collision_id = 0;
    uint32_t wrap_id = 0;
    uint32_t post_wrap_id = 0;
    universe_block_test_set_next_id(id);
    assert(universe_block_register("disk1", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &operations, &disk, &collision_id));
    assert(collision_id != id);

    universe_block_test_set_next_id(UINT32_MAX);
    assert(universe_block_register("disk2", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &operations, &disk, &wrap_id));
    assert(wrap_id == UINT32_MAX);

    universe_block_test_set_next_id(id);
    assert(universe_block_register("disk3", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &operations, &disk, &post_wrap_id));
    assert(post_wrap_id != id && post_wrap_id != collision_id &&
           post_wrap_id != wrap_id);

    assert(universe_block_unregister(collision_id));
    assert(universe_block_unregister(wrap_id));
    assert(universe_block_unregister(post_wrap_id));
    assert(universe_block_count() == 1);

    assert(universe_block_unregister(id));
    assert(!universe_block_unregister(id));
    assert(universe_block_count() == 0);
    assert(!universe_block_get_info(id, &info));
    assert(!universe_block_read(id, 0, 1, output));

    uint32_t replacement_id = 0;
    assert(universe_block_register("disk0", TEST_SECTOR_SIZE, TEST_SECTORS,
                                   &operations, &disk, &replacement_id));
    assert(replacement_id != id);
    assert(universe_block_count() == 1);

    puts("UniverseOS block-device tests: PASS");
    return 0;
}
