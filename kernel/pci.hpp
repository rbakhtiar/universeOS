#pragma once
#include <stdint.h>

namespace PCI {
struct Device {
    uint8_t bus;
    uint8_t slot;
    uint8_t function;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t programming_interface;
    uint8_t header_type;
};

inline bool present(uint32_t id_register) {
    return static_cast<uint16_t>(id_register) != 0xFFFF;
}

inline bool is_virtio_block(const Device& device) {
    if (device.vendor_id != 0x1AF4)
        return false;
    // Transitional VirtIO block and modern VirtIO block PCI IDs.
    return device.device_id == 0x1001 || device.device_id == 0x1042;
}

#if defined(__x86_64__)
inline uint32_t config_read(uint8_t bus, uint8_t slot,
                            uint8_t function, uint8_t offset) {
    if (slot >= 32 || function >= 8)
        return 0xFFFFFFFFU;
    const uint32_t address = 0x80000000U |
        (static_cast<uint32_t>(bus) << 16) |
        (static_cast<uint32_t>(slot) << 11) |
        (static_cast<uint32_t>(function) << 8) |
        (static_cast<uint32_t>(offset) & 0xFCU);
    uint32_t value;
    asm volatile("outl %0, %1" : : "a"(address), "Nd"(0xCF8));
    asm volatile("inl %1, %0" : "=a"(value) : "Nd"(0xCFC));
    return value;
}

// Enumerates PCI configuration mechanism #1 devices on all bus numbers.
// The callback is optional and is called once for every present function.
// This is discovery only: BARs, MSI/MSI-X, DMA and device queues are untouched.
inline uint32_t enumerate(void (*callback)(const Device&)) {
    uint32_t found = 0;
    for (uint32_t bus = 0; bus < 256; ++bus) {
        for (uint32_t slot = 0; slot < 32; ++slot) {
            const uint32_t id0 = config_read(
                static_cast<uint8_t>(bus), static_cast<uint8_t>(slot), 0, 0x00);
            if (!present(id0))
                continue;
            const uint32_t header0 = config_read(
                static_cast<uint8_t>(bus), static_cast<uint8_t>(slot), 0, 0x0C);
            const uint8_t header_type = static_cast<uint8_t>(header0 >> 16);
            const uint32_t functions = (header_type & 0x80U) ? 8U : 1U;
            for (uint32_t function = 0; function < functions; ++function) {
                const uint32_t id = function == 0 ? id0 : config_read(
                    static_cast<uint8_t>(bus), static_cast<uint8_t>(slot),
                    static_cast<uint8_t>(function), 0x00);
                if (!present(id))
                    continue;
                const uint32_t class_reg = config_read(
                    static_cast<uint8_t>(bus), static_cast<uint8_t>(slot),
                    static_cast<uint8_t>(function), 0x08);
                const uint32_t hdr = function == 0 ? header0 : config_read(
                    static_cast<uint8_t>(bus), static_cast<uint8_t>(slot),
                    static_cast<uint8_t>(function), 0x0C);
                Device device{
                    static_cast<uint8_t>(bus), static_cast<uint8_t>(slot),
                    static_cast<uint8_t>(function),
                    static_cast<uint16_t>(id),
                    static_cast<uint16_t>(id >> 16),
                    static_cast<uint8_t>(class_reg >> 24),
                    static_cast<uint8_t>(class_reg >> 16),
                    static_cast<uint8_t>(class_reg >> 8),
                    static_cast<uint8_t>(hdr >> 16)
                };
                ++found;
                if (callback)
                    callback(device);
            }
        }
    }
    return found;
}
#endif
}
