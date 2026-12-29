#include <stdint.h>
#include <stddef.h>

#include "ata_pio.h"
#include "block.h"

#define ATA_CHANNELS 2U
#define ATA_DRIVES_PER_CHANNEL 2U
#define ATA_MAX_DEVICES (ATA_CHANNELS * ATA_DRIVES_PER_CHANNEL)
#define ATA_SECTOR_SIZE 512U
#define ATA_MAX_LBA28 0x0FFFFFFFULL
#define ATA_POLL_LIMIT 1000000U

#define ATA_REG_DATA       0U
#define ATA_REG_ERROR      1U
#define ATA_REG_FEATURES   1U
#define ATA_REG_SECCOUNT0  2U
#define ATA_REG_LBA0       3U
#define ATA_REG_LBA1       4U
#define ATA_REG_LBA2       5U
#define ATA_REG_HDDEVSEL   6U
#define ATA_REG_COMMAND    7U
#define ATA_REG_STATUS     7U

#define ATA_CMD_READ_PIO   0x20U
#define ATA_CMD_WRITE_PIO  0x30U
#define ATA_CMD_IDENTIFY   0xECU
#define ATA_CMD_CACHE_FLUSH 0xE7U

#define ATA_SR_ERR  0x01U
#define ATA_SR_DRQ  0x08U
#define ATA_SR_DF   0x20U
#define ATA_SR_BSY  0x80U

typedef struct AtaChannel {
    uint16_t base;
    uint16_t control;
} AtaChannel;

typedef struct AtaDevice {
    AtaChannel *channel;
    uint8_t drive;
    uint8_t active;
    uint32_t device_id;
    uint64_t sector_count;
} AtaDevice;

static AtaChannel channels[ATA_CHANNELS] = {
    {0x1F0U, 0x3F6U},
    {0x170U, 0x376U}
};
static AtaDevice devices[ATA_MAX_DEVICES];
static uint32_t device_count = 0;
static int ata_ready = 0;

#ifdef UNIVERSE_ATA_TEST
#define ATA_TEST_SECTORS 16U
static uint8_t test_present[ATA_CHANNELS][ATA_DRIVES_PER_CHANNEL];
static uint16_t test_identify[256];
static uint8_t test_disk[ATA_TEST_SECTORS * ATA_SECTOR_SIZE];
static uint8_t test_registers[ATA_CHANNELS][8];
static uint8_t test_status = 0;
static uint8_t test_selected_channel = 0;
static uint8_t test_selected_drive = 0;
static uint8_t test_mode = 0;
static uint32_t test_words_left = 0;
static uint32_t test_word_index = 0;
static uint32_t test_sector_index = 0;
static uint32_t test_transfer_sectors = 0;
static uint32_t test_lba = 0;

static int test_decode_port(uint16_t port, uint8_t *channel, uint8_t *reg) {
    if (port >= 0x1F0U && port <= 0x1F7U) {
        *channel = 0;
        *reg = (uint8_t)(port - 0x1F0U);
        return 1;
    }
    if (port >= 0x170U && port <= 0x177U) {
        *channel = 1;
        *reg = (uint8_t)(port - 0x170U);
        return 1;
    }
    return 0;
}

static uint8_t io_read8(uint16_t port) {
    uint8_t channel = 0, reg = 0;
    if (test_decode_port(port, &channel, &reg)) {
        if (reg == ATA_REG_STATUS)
            return test_status;
        if (reg == ATA_REG_ERROR)
            return 0;
        return test_registers[channel][reg];
    }
    if (port == 0x3F6U || port == 0x376U)
        return test_status;
    return 0xFFU;
}

static void io_write8(uint16_t port, uint8_t value) {
    uint8_t channel = 0, reg = 0;
    if (!test_decode_port(port, &channel, &reg))
        return;

    if (reg == ATA_REG_HDDEVSEL) {
        test_selected_channel = channel;
        test_selected_drive = (value >> 4) & 1U;
    }
    test_registers[channel][reg] = value;
    if (reg != ATA_REG_COMMAND)
        return;

    const uint8_t drive = test_selected_drive;
    if (!test_present[channel][drive]) {
        test_status = 0;
        test_mode = 0;
        return;
    }

    if (value == ATA_CMD_IDENTIFY) {
        test_mode = 1;
        test_word_index = 0;
        test_status = ATA_SR_DRQ;
        return;
    }

    if (value == ATA_CMD_READ_PIO || value == ATA_CMD_WRITE_PIO) {
        test_mode = value == ATA_CMD_READ_PIO ? 2U : 3U;
        test_transfer_sectors = test_registers[channel][ATA_REG_SECCOUNT0];
        if (test_transfer_sectors == 0)
            test_transfer_sectors = 256U;
        test_sector_index = 0;
        test_word_index = 0;
        test_words_left = 0;
        test_lba = (uint32_t)test_registers[channel][ATA_REG_LBA0] |
                   ((uint32_t)test_registers[channel][ATA_REG_LBA1] << 8) |
                   ((uint32_t)test_registers[channel][ATA_REG_LBA2] << 16) |
                   ((uint32_t)(test_registers[channel][ATA_REG_HDDEVSEL] & 0x0FU) << 24);
        test_status = ATA_SR_DRQ;
        return;
    }

    if (value == ATA_CMD_CACHE_FLUSH) {
        test_mode = 0;
        test_status = 0x40U;
        return;
    }
    test_status = ATA_SR_ERR;
}

static uint16_t io_read16(uint16_t port) {
    uint8_t channel = 0, reg = 0;
    if (!test_decode_port(port, &channel, &reg) || reg != ATA_REG_DATA)
        return 0xFFFFU;

    if (test_mode == 1U) {
        const uint16_t value = test_identify[test_word_index++];
        if (test_word_index >= 256U) {
            test_mode = 0;
            test_status = 0x40U;
        }
        return value;
    }

    if (test_mode != 2U || test_lba + test_sector_index >= ATA_TEST_SECTORS)
        return 0xFFFFU;

    const uint32_t offset =
        (test_lba + test_sector_index) * ATA_SECTOR_SIZE +
        test_word_index * 2U;
    const uint16_t value = (uint16_t)test_disk[offset] |
                           ((uint16_t)test_disk[offset + 1U] << 8);
    ++test_word_index;
    if (test_word_index == 256U) {
        test_word_index = 0;
        ++test_sector_index;
        if (test_sector_index >= test_transfer_sectors) {
            test_mode = 0;
            test_status = 0x40U;
        }
    }
    return value;
}

static void io_write16(uint16_t port, uint16_t value) {
    uint8_t channel = 0, reg = 0;
    if (!test_decode_port(port, &channel, &reg) || reg != ATA_REG_DATA ||
        test_mode != 3U ||
        test_lba + test_sector_index >= ATA_TEST_SECTORS)
        return;

    const uint32_t offset =
        (test_lba + test_sector_index) * ATA_SECTOR_SIZE +
        test_word_index * 2U;
    test_disk[offset] = (uint8_t)value;
    test_disk[offset + 1U] = (uint8_t)(value >> 8);
    ++test_word_index;
    if (test_word_index == 256U) {
        test_word_index = 0;
        ++test_sector_index;
        if (test_sector_index >= test_transfer_sectors) {
            test_mode = 0;
            test_status = 0x40U;
        }
    }
}
#else
static uint8_t io_read8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void io_write8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static uint16_t io_read16(uint16_t port) {
    uint16_t value;
    __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void io_write16(uint16_t port, uint16_t value) {
    __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}
#endif

static void ata_delay_400ns(const AtaChannel *channel) {
    (void)io_read8(channel->control);
    (void)io_read8(channel->control);
    (void)io_read8(channel->control);
    (void)io_read8(channel->control);
}

/* Poll only; a timeout or device error is returned as failure. */
static int ata_wait_status(const AtaDevice *device, int require_drq) {
    if (!device || !device->channel)
        return 0;

    for (uint32_t i = 0; i < ATA_POLL_LIMIT; ++i) {
        const uint8_t status =
            io_read8(device->channel->base + ATA_REG_STATUS);
        if (status == 0 || status == 0xFFU)
            return 0;
        if (status & ATA_SR_BSY)
            continue;
        if (status & (ATA_SR_ERR | ATA_SR_DF))
            return 0;
        if (!require_drq || (status & ATA_SR_DRQ))
            return 1;
    }
    return 0;
}

static void ata_select(const AtaDevice *device, uint8_t lba_high) {
    io_write8(device->channel->base + ATA_REG_HDDEVSEL,
              (uint8_t)(0xE0U | (device->drive << 4) | (lba_high & 0x0FU)));
    ata_delay_400ns(device->channel);
}

static int ata_identify(AtaDevice *device) {
    if (!device || !device->channel)
        return 0;

    const uint16_t base = device->channel->base;
    io_write8(device->channel->control, 0x02U); /* Disable device IRQs: polling. */
    io_write8(base + ATA_REG_HDDEVSEL,
              (uint8_t)(0xA0U | (device->drive << 4)));
    ata_delay_400ns(device->channel);

    io_write8(base + ATA_REG_SECCOUNT0, 0);
    io_write8(base + ATA_REG_LBA0, 0);
    io_write8(base + ATA_REG_LBA1, 0);
    io_write8(base + ATA_REG_LBA2, 0);
    io_write8(base + ATA_REG_COMMAND, ATA_CMD_IDENTIFY);

    uint8_t status = io_read8(base + ATA_REG_STATUS);
    if (status == 0 || status == 0xFFU)
        return 0;
    if (!ata_wait_status(device, 1))
        return 0;

    uint16_t identify[256];
    for (uint32_t i = 0; i < 256U; ++i)
        identify[i] = io_read16(base + ATA_REG_DATA);

    if (!(identify[49] & (1U << 9)))
        return 0;

    const uint64_t sectors =
        ((uint64_t)identify[61] << 16) | identify[60];
    if (sectors == 0)
        return 0;

    device->sector_count = sectors > 0x10000000ULL ?
        0x10000000ULL : sectors;
    return 1;
}

static int ata_transfer(AtaDevice *device, uint64_t lba,
                        uint32_t sector_count, void *buffer, int write) {
    if (!device || !device->active || !buffer ||
        lba > ATA_MAX_LBA28 || lba >= device->sector_count ||
        (uint64_t)sector_count > device->sector_count - lba ||
        (uint64_t)sector_count > ATA_MAX_LBA28 + 1ULL - lba)
        return 0;

    uint8_t *bytes = (uint8_t *)buffer;
    uint32_t completed = 0;
    while (completed < sector_count) {
        uint32_t chunk = sector_count - completed;
        if (chunk > 255U)
            chunk = 255U;

        const uint32_t current_lba = (uint32_t)(lba + completed);
        ata_select(device, (uint8_t)(current_lba >> 24));
        const uint16_t base = device->channel->base;
        io_write8(base + ATA_REG_FEATURES, 0);
        io_write8(base + ATA_REG_SECCOUNT0, (uint8_t)chunk);
        io_write8(base + ATA_REG_LBA0, (uint8_t)current_lba);
        io_write8(base + ATA_REG_LBA1, (uint8_t)(current_lba >> 8));
        io_write8(base + ATA_REG_LBA2, (uint8_t)(current_lba >> 16));
        io_write8(base + ATA_REG_COMMAND,
                  write ? ATA_CMD_WRITE_PIO : ATA_CMD_READ_PIO);

        for (uint32_t sector = 0; sector < chunk; ++sector) {
            if (!ata_wait_status(device, 1))
                return 0;

            uint8_t *sector_buffer =
                bytes + (uint64_t)(completed + sector) * ATA_SECTOR_SIZE;
            if (write) {
                for (uint32_t word = 0; word < 256U; ++word) {
                    const uint16_t value =
                        (uint16_t)sector_buffer[word * 2U] |
                        ((uint16_t)sector_buffer[word * 2U + 1U] << 8);
                    io_write16(base + ATA_REG_DATA, value);
                }
            } else {
                for (uint32_t word = 0; word < 256U; ++word) {
                    const uint16_t value = io_read16(base + ATA_REG_DATA);
                    sector_buffer[word * 2U] = (uint8_t)value;
                    sector_buffer[word * 2U + 1U] = (uint8_t)(value >> 8);
                }
            }
        }

        if (!ata_wait_status(device, 0))
            return 0;
        completed += chunk;
    }
    return 1;
}

static int ata_block_read(void *context, uint64_t lba,
                          uint32_t sector_count, void *buffer) {
    return ata_transfer((AtaDevice *)context, lba, sector_count, buffer, 0);
}

static int ata_block_write(void *context, uint64_t lba,
                           uint32_t sector_count, const void *buffer) {
    return ata_transfer((AtaDevice *)context, lba, sector_count,
                        (void *)buffer, 1);
}

static int ata_block_flush(void *context) {
    AtaDevice *device = (AtaDevice *)context;
    if (!device || !device->active)
        return 0;
    const uint16_t base = device->channel->base;
    ata_select(device, 0);
    io_write8(base + ATA_REG_COMMAND, ATA_CMD_CACHE_FLUSH);
    return ata_wait_status(device, 0);
}

static void clear_device(AtaDevice *device) {
    if (!device)
        return;
    device->channel = 0;
    device->drive = 0;
    device->active = 0;
    device->device_id = 0;
    device->sector_count = 0;
}

int universe_ata_pio_init(void) {
    if (ata_ready)
        return (int)device_count;
    if (!universe_block_init())
        return -1;

    device_count = 0;
    for (uint32_t channel = 0; channel < ATA_CHANNELS; ++channel) {
        for (uint32_t drive = 0; drive < ATA_DRIVES_PER_CHANNEL; ++drive) {
            AtaDevice *device = &devices[channel * 2U + drive];
            clear_device(device);
            device->channel = &channels[channel];
            device->drive = (uint8_t)drive;
            if (!ata_identify(device)) {
                clear_device(device);
                continue;
            }

            char name[UNIVERSE_BLOCK_NAME_MAX + 1U] = {0};
            name[0] = 'a';
            name[1] = 't';
            name[2] = 'a';
            name[3] = (char)('0' + channel);
            name[4] = drive == 0 ? 'm' : 's';
            name[5] = '\0';

            const UniverseBlockDeviceOps operations = {
                .read = ata_block_read,
                .write = ata_block_write,
                .flush = ata_block_flush,
                .flags = UNIVERSE_BLOCK_FLAG_FLUSH_REQUIRED
            };
            uint32_t id = 0;
            if (!universe_block_register(name, ATA_SECTOR_SIZE,
                    device->sector_count, &operations, device, &id)) {
                clear_device(device);
                continue;
            }

            device->device_id = id;
            device->active = 1;
            ++device_count;
        }
    }

    ata_ready = 1;
    return (int)device_count;
}

void universe_ata_pio_shutdown(void) {
    for (uint32_t i = 0; i < ATA_MAX_DEVICES; ++i) {
        if (devices[i].active)
            (void)universe_block_unregister(devices[i].device_id);
        clear_device(&devices[i]);
    }
    device_count = 0;
    ata_ready = 0;
}

uint32_t universe_ata_pio_device_count(void) {
    return device_count;
}

int universe_ata_pio_get_device_id(uint32_t index, uint32_t *device_id_out) {
    if (!device_id_out || index >= device_count)
        return 0;
    uint32_t found = 0;
    for (uint32_t i = 0; i < ATA_MAX_DEVICES; ++i) {
        if (!devices[i].active)
            continue;
        if (found++ == index) {
            *device_id_out = devices[i].device_id;
            return 1;
        }
    }
    return 0;
}

#ifdef UNIVERSE_ATA_TEST
void universe_ata_pio_test_reset(void) {
    for (uint32_t channel = 0; channel < ATA_CHANNELS; ++channel)
        for (uint32_t drive = 0; drive < ATA_DRIVES_PER_CHANNEL; ++drive)
            test_present[channel][drive] = 0;

    test_present[0][0] = 1;
    for (uint32_t i = 0; i < 256U; ++i)
        test_identify[i] = 0;
    test_identify[49] = (1U << 9);
    test_identify[60] = ATA_TEST_SECTORS;
    test_identify[61] = 0;
    for (uint32_t i = 0; i < sizeof(test_disk); ++i)
        test_disk[i] = 0;

    for (uint32_t channel = 0; channel < ATA_CHANNELS; ++channel)
        for (uint32_t reg = 0; reg < 8U; ++reg)
            test_registers[channel][reg] = 0;

    test_status = 0;
    test_selected_channel = 0;
    test_selected_drive = 0;
    test_mode = 0;
    test_words_left = 0;
    test_word_index = 0;
    test_sector_index = 0;
    test_transfer_sectors = 0;
    test_lba = 0;
    for (uint32_t i = 0; i < ATA_MAX_DEVICES; ++i)
        clear_device(&devices[i]);
    device_count = 0;
    ata_ready = 0;
}

void universe_ata_pio_test_set_present(uint8_t channel, uint8_t drive,
                                       int present) {
    if (channel < ATA_CHANNELS && drive < ATA_DRIVES_PER_CHANNEL)
        test_present[channel][drive] = present != 0;
}

uint8_t *universe_ata_pio_test_disk(void) {
    return test_disk;
}
#endif
