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
