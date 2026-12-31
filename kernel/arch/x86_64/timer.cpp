#include "timer.hpp"

namespace {
constexpr uint16_t PIC_MASTER_COMMAND = 0x20;
constexpr uint16_t PIC_MASTER_DATA = 0x21;
constexpr uint16_t PIC_SLAVE_COMMAND = 0xA0;
constexpr uint16_t PIC_SLAVE_DATA = 0xA1;
constexpr uint16_t PIT_CHANNEL0 = 0x40;
constexpr uint16_t PIT_COMMAND = 0x43;
constexpr uint8_t PIC_EOI = 0x20;
constexpr uint8_t PIC_READ_ISR = 0x0B;
constexpr uint32_t PIT_INPUT_HZ = 1193182;
constexpr uint16_t PIT_DIVISOR = static_cast<uint16_t>(PIT_INPUT_HZ / 100);

volatile uint64_t timer_ticks = 0;
volatile uint64_t irq_counts[16] = {};
volatile uint64_t spurious_irq_counts = 0;
bool initialized = false;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_wait() {
    outb(0x80, 0);
}

static bool is_spurious_irq(uint8_t irq) {
    // IRQ7 and IRQ15 can be raised by the PIC without a corresponding ISR bit.
    if (irq == 7) {
        outb(PIC_MASTER_COMMAND, PIC_READ_ISR);
        return (inb(PIC_MASTER_COMMAND) & 0x80) == 0;
    }
    if (irq == 15) {
        outb(PIC_SLAVE_COMMAND, PIC_READ_ISR);
        return (inb(PIC_SLAVE_COMMAND) & 0x80) == 0;
    }
    return false;
}
}

extern "C" void interrupt_irq_handler(uint64_t vector) {
    if (vector < 32 || vector >= 48)
        return;

    const uint8_t irq = static_cast<uint8_t>(vector - 32);
    if (is_spurious_irq(irq)) {
        spurious_irq_counts = spurious_irq_counts + 1;
        // A spurious IRQ15 came through the slave, so only the master needs EOI.
        if (irq == 15)
            outb(PIC_MASTER_COMMAND, PIC_EOI);
        // A spurious IRQ7 requires no EOI.
        return;
    }

    irq_counts[irq] = irq_counts[irq] + 1;
    if (irq == 0)
        timer_ticks = timer_ticks + 1;

    if (irq >= 8)
        outb(PIC_SLAVE_COMMAND, PIC_EOI);
    outb(PIC_MASTER_COMMAND, PIC_EOI);
}

namespace Timer {
bool initialize() {
    asm volatile("cli" : : : "memory");
    initialized = false;
    timer_ticks = 0;
    spurious_irq_counts = 0;
    for (uint8_t irq = 0; irq < 16; ++irq)
        irq_counts[irq] = 0;

    outb(PIC_MASTER_DATA, 0xFF);
    outb(PIC_SLAVE_DATA, 0xFF);

    outb(PIC_MASTER_COMMAND, 0x11);
    io_wait();
    outb(PIC_SLAVE_COMMAND, 0x11);
    io_wait();
    outb(PIC_MASTER_DATA, 0x20);
    io_wait();
    outb(PIC_SLAVE_DATA, 0x28);
    io_wait();
    outb(PIC_MASTER_DATA, 0x04);
    io_wait();
    outb(PIC_SLAVE_DATA, 0x02);
    io_wait();
    outb(PIC_MASTER_DATA, 0x01);
    io_wait();
    outb(PIC_SLAVE_DATA, 0x01);
    io_wait();

    // Enable only IRQ0; device IRQs remain masked until drivers are ready.
    outb(PIC_MASTER_DATA, 0xFE);
    outb(PIC_SLAVE_DATA, 0xFF);

    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, static_cast<uint8_t>(PIT_DIVISOR & 0xFF));
    outb(PIT_CHANNEL0, static_cast<uint8_t>((PIT_DIVISOR >> 8) & 0xFF));

    initialized = true;
    asm volatile("sti" : : : "memory");
    return true;
}

bool is_initialized() { return initialized; }
uint64_t ticks() { return timer_ticks; }

uint64_t irq_count(uint8_t irq) {
    return irq < 16 ? irq_counts[irq] : 0;
}

uint64_t spurious_irq_count() {
    return spurious_irq_counts;
}

bool self_test() {
    if (!initialized)
        return false;

    const uint64_t start = ticks();
    uint64_t budget = 100000000;
    while ((ticks() - start) < 3 && budget != 0) {
        asm volatile("pause");
        --budget;
    }
    return (ticks() - start) >= 3 && irq_count(0) >= 3;
}
}
