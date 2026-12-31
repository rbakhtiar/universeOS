#include "apic.hpp"
#include "vmm.hpp"
#include "cpu.hpp"
#include <stdint.h>

namespace {
constexpr uint32_t IA32_APIC_BASE_MSR = 0x1B;
constexpr uint64_t APIC_BASE_ENABLE = 1ULL << 11;
constexpr uint64_t APIC_X2_ENABLE = 1ULL << 10;
constexpr uint64_t APIC_PHYSICAL_MASK = 0x000FFFFFFFFFF000ULL;
constexpr uint64_t APIC_MSR_BASE_MASK = 0x0000000FFFFFF000ULL;
constexpr uint64_t LAPIC_VA = 0x0000600000000000ULL;
constexpr uint64_t IOAPIC_VA_BASE = LAPIC_VA + 0x10000;
constexpr uint32_t LAPIC_SVR = 0x0F0;
constexpr uint32_t LAPIC_TPR = 0x080;
constexpr uint32_t LAPIC_LVT_TIMER = 0x320;
constexpr uint32_t LAPIC_LVT_THERMAL = 0x330;
constexpr uint32_t LAPIC_LVT_PERF = 0x340;
constexpr uint32_t LAPIC_LVT_LINT0 = 0x350;
constexpr uint32_t LVT_DELIVERY_EXTINT = (7U << 8) | (1U << 15);
constexpr uint32_t LAPIC_LVT_LINT1 = 0x360;
constexpr uint32_t LAPIC_LVT_ERROR = 0x370;
constexpr uint32_t IOAPIC_REG_SELECT = 0x00;
constexpr uint32_t IOAPIC_REG_WINDOW = 0x10;
constexpr uint32_t IOAPIC_REG_VERSION = 0x01;
constexpr uint32_t IOAPIC_REG_REDIR_BASE = 0x10;
constexpr uint32_t IOAPIC_MAX_REDIR = 119;

volatile uint32_t* lapic = nullptr;
uint32_t initialized_io_apics = 0;
bool ready = false;

uint64_t read_msr(uint32_t msr) {
    uint32_t low = 0, high = 0;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return (static_cast<uint64_t>(high) << 32) | low;
}
void write_msr(uint32_t msr, uint64_t value) {
    asm volatile("wrmsr" : : "c"(msr),
        "a"(static_cast<uint32_t>(value)),
        "d"(static_cast<uint32_t>(value >> 32)) : "memory");
}
bool map_mmio(uint64_t physical, uint64_t virtual_address) {
    const uint64_t page = physical & ~(VirtualMemory::PAGE_SIZE - 1);
    if ((page & ~APIC_PHYSICAL_MASK) != 0)
        return false;
    uint64_t flags = VirtualMemory::PAGE_PRESENT | VirtualMemory::PAGE_WRITABLE |
        VirtualMemory::PAGE_CACHE_DISABLE | VirtualMemory::PAGE_WRITE_THROUGH;
    if (VirtualMemory::supports_no_execute())
        flags |= VirtualMemory::PAGE_NO_EXECUTE;
    return VirtualMemory::map_page(virtual_address, page, flags);
}
uint32_t lapic_read(uint32_t offset) {
    return lapic[offset / 4];
}
void lapic_write(uint32_t offset, uint32_t value) {
    lapic[offset / 4] = value;
    (void)lapic_read(LAPIC_TPR); // Complete the posted MMIO write.
}
uint32_t ioapic_read(volatile uint32_t* io, uint8_t reg) {
    io[IOAPIC_REG_SELECT / 4] = reg;
    return io[IOAPIC_REG_WINDOW / 4];
}
void ioapic_write(volatile uint32_t* io, uint8_t reg, uint32_t value) {
    io[IOAPIC_REG_SELECT / 4] = reg;
    io[IOAPIC_REG_WINDOW / 4] = value;
    (void)io[IOAPIC_REG_WINDOW / 4];
}
}

namespace APIC {
bool initialize(const ACPI::MadtInfo& madt) {
    ready = false;
    initialized_io_apics = 0;
    if (!CPU::information().has_apic || !CPU::information().has_msr ||
        !VirtualMemory::is_initialized() ||
        madt.io_apic_count > 16)
        return false;

    uint64_t apic_base_msr = read_msr(IA32_APIC_BASE_MSR);
    // x2APIC uses MSR-based register access; do not reinterpret it as MMIO.
    if (apic_base_msr & APIC_X2_ENABLE)
        return false;

    uint64_t local_physical = madt.has_local_apic_address_override
        ? madt.local_apic_address_override : madt.local_apic_address;
    if (local_physical == 0 || (local_physical & 0xFFF) != 0 ||
        (local_physical & ~APIC_MSR_BASE_MASK) != 0)
        return false;

    for (uint32_t i = 0; i < madt.io_apic_count; ++i) {
        const uint64_t physical = madt.io_apics[i].physical_address;
        const uint64_t virtual_address = IOAPIC_VA_BASE +
            static_cast<uint64_t>(i) * VirtualMemory::PAGE_SIZE;
        if (physical == 0 || (physical & 0xFFF) != 0 ||
            !map_mmio(physical, virtual_address))
            return false;

        auto* io = reinterpret_cast<volatile uint32_t*>(virtual_address);
        const uint32_t version = ioapic_read(io, IOAPIC_REG_VERSION);
        const uint32_t max_redir = (version >> 16) & 0xFF;
        if (max_redir > IOAPIC_MAX_REDIR)
            return false;

        // Mask every pin before enabling the local APIC. No device routes are
        // enabled yet; PIC/PIT continues to deliver the existing timer IRQ.
        for (uint32_t pin = 0; pin <= max_redir; ++pin) {
            const uint8_t low_reg = static_cast<uint8_t>(
                IOAPIC_REG_REDIR_BASE + pin * 2);
            const uint32_t low = ioapic_read(io, low_reg);
            ioapic_write(io, low_reg, low | (1U << 16));
        }
        ++initialized_io_apics;
    }

    const uint64_t local_page = local_physical & ~(VirtualMemory::PAGE_SIZE - 1);
    apic_base_msr = (apic_base_msr & ~APIC_MSR_BASE_MASK) |
        (local_page & APIC_MSR_BASE_MASK) | APIC_BASE_ENABLE;
    write_msr(IA32_APIC_BASE_MSR, apic_base_msr);
    if ((read_msr(IA32_APIC_BASE_MSR) & APIC_BASE_ENABLE) == 0)
        return false;

    if (!map_mmio(local_page, LAPIC_VA))
        return false;
    lapic = reinterpret_cast<volatile uint32_t*>(LAPIC_VA);

    // Keep all local interrupt sources masked until their drivers and handlers
    // exist. Vector 0xFF is installed as the architectural spurious vector.
    lapic_write(LAPIC_TPR, 0);
    lapic_write(LAPIC_LVT_TIMER, 1U << 16);
    lapic_write(LAPIC_LVT_THERMAL, 1U << 16);
    lapic_write(LAPIC_LVT_PERF, 1U << 16);
    // Route the legacy 8259 PIC through LINT0 in virtual-wire ExtINT mode.
    // Masking LINT0 here would stop PIC/PIT interrupts once the LAPIC is enabled.
    lapic_write(LAPIC_LVT_LINT0, LVT_DELIVERY_EXTINT);
    lapic_write(LAPIC_LVT_LINT1, 1U << 16);
    lapic_write(LAPIC_LVT_ERROR, 1U << 16);
    lapic_write(LAPIC_SVR, (1U << 8) | 0xFFU);

    ready = (lapic_read(LAPIC_SVR) & (1U << 8)) != 0;
    return ready;
}
bool is_initialized() { return ready; }
uint32_t io_apic_count() { return initialized_io_apics; }
}
