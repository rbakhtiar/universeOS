#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Legacy IDE compatibility-mode ATA PIO (LBA28, 512-byte sectors). */
int universe_ata_pio_init(void);
void universe_ata_pio_shutdown(void);
uint32_t universe_ata_pio_device_count(void);
int universe_ata_pio_get_device_id(uint32_t index, uint32_t *device_id_out);

#ifdef UNIVERSE_ATA_TEST
void universe_ata_pio_test_reset(void);
void universe_ata_pio_test_set_present(uint8_t channel, uint8_t drive,
                                       int present);
uint8_t *universe_ata_pio_test_disk(void);
#endif

#ifdef __cplusplus
}
#endif
