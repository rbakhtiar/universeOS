#include <stdint.h>
#include "pci.h"
#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA 0xCFC
static UniversePciDevice discovered[UNIVERSE_PCI_MAX_DEVICES];
static uint32_t discovered_count = 0;
#ifdef UNIVERSE_PCI_TEST
static UniversePciTestConfigReader test_reader = 0;
static void *test_reader_context = 0;
void universe_pci_test_set_config_reader(UniversePciTestConfigReader reader,
                                          void *context) {
    test_reader = reader;
    test_reader_context = context;
}
#endif
static uint32_t pci_read_config32(uint8_t bus, uint8_t device,
                                  uint8_t function, uint8_t offset) {
#ifdef UNIVERSE_PCI_TEST
    if (!test_reader) return UINT32_MAX;
    return test_reader(bus, device, function, (uint8_t)(offset & 0xFC),
                       test_reader_context);
#else
    const uint32_t address = 0x80000000U |
        ((uint32_t)bus << 16) | ((uint32_t)device << 11) |
        ((uint32_t)function << 8) | ((uint32_t)offset & 0xFCU);
    uint32_t value;
    __asm__ volatile("outl %0, %1" : : "a"(address), "Nd"((uint16_t)PCI_CONFIG_ADDRESS));
    __asm__ volatile("inl %1, %0" : "=a"(value) : "Nd"((uint16_t)PCI_CONFIG_DATA));
    return value;
#endif
}
static uint8_t pci_read_config8(uint8_t bus, uint8_t device,
                                uint8_t function, uint8_t offset) {
    const uint32_t value = pci_read_config32(bus, device, function, offset);
    return (uint8_t)((value >> ((offset & 3U) * 8U)) & 0xFFU);
}
static void read_device(uint8_t bus, uint8_t device, uint8_t function,
                        uint32_t identity, UniversePciDevice *out) {
    const uint32_t class_register = pci_read_config32(bus, device, function, 0x08);
    const uint32_t header_register = pci_read_config32(bus, device, function, 0x0C);
    out->bus = bus;
    out->device = device;
    out->function = function;
    out->vendor_id = (uint16_t)(identity & 0xFFFFU);
    out->device_id = (uint16_t)(identity >> 16);
    out->revision = (uint8_t)(class_register & 0xFFU);
    out->programming_interface = (uint8_t)((class_register >> 8) & 0xFFU);
    out->subclass = (uint8_t)((class_register >> 16) & 0xFFU);
    out->class_code = (uint8_t)((class_register >> 24) & 0xFFU);
    out->header_type = (uint8_t)((header_register >> 16) & 0xFFU);
    out->interrupt_line = pci_read_config8(bus, device, function, 0x3C);
    out->interrupt_pin = pci_read_config8(bus, device, function, 0x3D);
    uint8_t bar_count = 0;
    switch (out->header_type & 0x7FU) {
        case 0: bar_count = 6; break;
        case 1: bar_count = 2; break;
        default: bar_count = 0; break;
    }
    for (uint8_t i = 0; i < 6; ++i)
        out->bars[i] = i < bar_count
            ? pci_read_config32(bus, device, function,
                                (uint8_t)(0x10U + (i * 4U)))
            : 0;
}
uint32_t universe_pci_scan(void) {
    discovered_count = 0;
    for (uint16_t bus = 0; bus < 256; ++bus) {
        for (uint8_t device = 0; device < 32; ++device) {
            const uint32_t identity0 =
                pci_read_config32((uint8_t)bus, device, 0, 0x00);
            if ((identity0 & 0xFFFFU) == 0xFFFFU) continue;
            const uint8_t header0 =
                pci_read_config8((uint8_t)bus, device, 0, 0x0E);
            const uint8_t function_limit = (header0 & 0x80U) ? 8U : 1U;
            for (uint8_t function = 0; function < function_limit; ++function) {
                const uint32_t identity = function == 0 ? identity0 :
                    pci_read_config32((uint8_t)bus, device, function, 0x00);
                if ((identity & 0xFFFFU) == 0xFFFFU) continue;
                if (discovered_count >= UNIVERSE_PCI_MAX_DEVICES)
                    return discovered_count;
                read_device((uint8_t)bus, device, function, identity,
                            &discovered[discovered_count]);
                ++discovered_count;
            }
        }
    }
    return discovered_count;
}
uint32_t universe_pci_count(void) { return discovered_count; }
int universe_pci_get(uint32_t index, UniversePciDevice *device_out) {
    if (!device_out || index >= discovered_count) return 0;
    *device_out = discovered[index];
    return 1;
}
