#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define UNIVERSE_PCI_MAX_DEVICES 256U
typedef struct UniversePciDevice {
    uint8_t bus, device, function, revision;
    uint8_t programming_interface, subclass, class_code, header_type;
    uint8_t interrupt_line, interrupt_pin;
    uint16_t vendor_id, device_id;
    uint32_t bars[6];
} UniversePciDevice;

typedef struct UniversePciBar {
    uint64_t base_address;
    uint8_t is_io;
    uint8_t is_64bit;
    uint8_t prefetchable;
} UniversePciBar;

/* Decode a BAR base address. The BAR size is not probed or inferred. */
int universe_pci_get_bar(uint32_t device_index, uint8_t bar_index,
                         UniversePciBar *bar_out);
/* Scan PCI configuration mechanism #1 and refresh the device list. */
uint32_t universe_pci_scan(void);
uint32_t universe_pci_count(void);
int universe_pci_get(uint32_t index, UniversePciDevice *device_out);
#ifdef UNIVERSE_PCI_TEST
typedef uint32_t (*UniversePciTestConfigReader)(
    uint8_t bus, uint8_t device, uint8_t function, uint8_t offset, void *context);
void universe_pci_test_set_config_reader(UniversePciTestConfigReader reader,
                                         void *context);
#endif
#ifdef __cplusplus
}
#endif
