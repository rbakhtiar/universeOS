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
static uint8_t pci_bar_count(uint8_t header_type) {
    switch (header_type & 0x7FU) {
        case 0: return 6;
        case 1: return 2;
        default: return 0;
    }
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
    const uint8_t bar_count = pci_bar_count(out->header_type);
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

int universe_pci_get_bar(uint32_t device_index, uint8_t bar_index,
                         UniversePciBar *bar_out) {
    if (!bar_out || device_index >= discovered_count)
        return 0;

    bar_out->base_address = 0;
    bar_out->is_io = 0;
    bar_out->is_64bit = 0;
    bar_out->prefetchable = 0;

    const UniversePciDevice *device = &discovered[device_index];
    const uint8_t count = pci_bar_count(device->header_type);
    if (bar_index >= count)
        return 0;

    /* A 64-bit BAR consumes the following slot as its upper address word. */
    for (uint8_t i = 0; i < bar_index; ++i) {
        const uint32_t previous = device->bars[i];
        if ((previous & 1U) == 0 &&
            ((previous >> 1) & 3U) == 2U) {
            if ((uint8_t)(i + 1U) == bar_index)
                return 0;
            ++i;
        }
    }

    const uint32_t raw = device->bars[bar_index];
    if (raw == 0 || raw == UINT32_MAX)
        return 0;

    if (raw & 1U) {
        bar_out->base_address = (uint64_t)(raw & 0xFFFFFFFCU);
        bar_out->is_io = 1;
        return 1;
    }

    const uint32_t memory_type = (raw >> 1) & 3U;
    const uint8_t prefetchable = (uint8_t)((raw >> 3) & 1U);

    if (memory_type == 0U) {
        bar_out->base_address = (uint64_t)(raw & 0xFFFFFFF0U);
        bar_out->prefetchable = prefetchable;
        return 1;
    }

    if (memory_type == 1U) {
        /* Legacy memory BAR constrained below 1 MiB. */
        bar_out->base_address = (uint64_t)(raw & 0x000FFFF0U);
        bar_out->prefetchable = prefetchable;
        return 1;
    }

    if (memory_type == 2U) {
        if ((uint8_t)(bar_index + 1U) >= count)
            return 0;
        bar_out->base_address =
            ((uint64_t)device->bars[bar_index + 1U] << 32) |
            (uint64_t)(raw & 0xFFFFFFF0U);
        bar_out->is_64bit = 1;
        bar_out->prefetchable = prefetchable;
        return 1;
    }

    /* Memory BAR type 3 is reserved by PCI. */
    return 0;
}
