#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "ata_pio.h"
#include "block.h"

#define TEST_SECTOR_SIZE 512U
#define TEST_DISK_SECTORS 16U

static void fill_pattern(uint8_t *data, uint32_t length, uint8_t seed) {
    for (uint32_t i = 0; i < length; ++i)
        data[i] = (uint8_t)(i * 29U + seed);
}

int main(void) {
    assert(universe_block_init());
    universe_ata_pio_test_reset();

    uint8_t *mock_disk = universe_ata_pio_test_disk();
    assert(mock_disk != 0);
    fill_pattern(mock_disk, TEST_SECTOR_SIZE * TEST_DISK_SECTORS, 0x43);

    assert(universe_ata_pio_init() == 1);
    assert(universe_ata_pio_device_count() == 1);
    assert(universe_ata_pio_init() == 1);

    uint32_t device_id = 0;
    assert(universe_ata_pio_get_device_id(0, &device_id));
    assert(device_id != 0);
    assert(!universe_ata_pio_get_device_id(1, &device_id));

    UniverseBlockDeviceInfo info = {0};
    assert(universe_block_get_info(device_id, &info));
    assert(info.sector_size == TEST_SECTOR_SIZE);
    assert(info.sector_count == TEST_DISK_SECTORS);
    assert(info.read_only == 0);
    assert((info.flags & UNIVERSE_BLOCK_FLAG_FLUSH_REQUIRED) != 0);

    uint8_t read_buffer[TEST_SECTOR_SIZE * 2U] = {0};
    assert(universe_block_read(device_id, 2, 2, read_buffer));
    for (uint32_t i = 0; i < sizeof(read_buffer); ++i)
        assert(read_buffer[i] == mock_disk[2U * TEST_SECTOR_SIZE + i]);

    uint8_t write_buffer[TEST_SECTOR_SIZE];
    fill_pattern(write_buffer, sizeof(write_buffer), 0xA9);
    assert(universe_block_write(device_id, 3, 1, write_buffer));
    for (uint32_t i = 0; i < sizeof(write_buffer); ++i)
        assert(mock_disk[3U * TEST_SECTOR_SIZE + i] == write_buffer[i]);
    assert(universe_block_flush(device_id));

    assert(!universe_block_read(device_id, TEST_DISK_SECTORS, 1,
                                read_buffer));
    assert(!universe_block_write(device_id, TEST_DISK_SECTORS - 1U, 2,
                                 write_buffer));

    universe_ata_pio_shutdown();
    assert(universe_ata_pio_device_count() == 0);
    assert(universe_block_count() == 0);

    /* An absent controller/drive must return cleanly without registering. */
    universe_ata_pio_test_reset();
    universe_ata_pio_test_set_present(0, 0, 0);
    assert(universe_ata_pio_init() == 0);
    assert(universe_ata_pio_device_count() == 0);
    universe_ata_pio_shutdown();

    puts("UniverseOS ATA PIO tests: PASS");
    return 0;
}
