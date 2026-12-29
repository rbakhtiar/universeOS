#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "kernel/interrupts.hpp"
#include "kernel/serial.hpp"

extern "C" {
void* isr_stub_table[32];
void* irq_stub_table[16];
}

struct TestInterruptFrame {
    uint64_t registers[15];
    uint64_t vector;
    uint64_t error_code;
    uint64_t instruction_pointer;
    uint64_t code_segment;
    uint64_t flags;
};

extern "C" void universe_irq_dispatch(TestInterruptFrame* frame);

namespace universe::serial {
bool initialize(uint16_t) { return true; }
bool ready() { return true; }
void write(char) {}
void print(const char*) {}
void print_hex(uint64_t) {}
void print_dec(uint64_t) {}
}

static void fake_stub() {}
static void count_irq(void* context) {
    ++*static_cast<uint32_t*>(context);
}
static void dispatch(uint8_t irq) {
    TestInterruptFrame frame = {};
    frame.vector = 32U + irq;
    universe_irq_dispatch(&frame);
}

int main() {
    const uintptr_t stub = reinterpret_cast<uintptr_t>(&fake_stub);
    for (uint32_t i = 0; i < 32; ++i)
        isr_stub_table[i] = reinterpret_cast<void*>(stub);
    for (uint32_t i = 0; i < 16; ++i)
        irq_stub_table[i] = reinterpret_cast<void*>(stub);

    assert(universe::interrupts::initialize());
    assert(universe::interrupts::test_port_value(0x21) == 0xFF);
    assert(universe::interrupts::test_port_value(0xA1) == 0xFF);
    assert(!universe::interrupts::test_cpu_interrupts_enabled());

    uint32_t master_calls = 0;
    assert(!universe::interrupts::register_irq_handler(16, count_irq, &master_calls));
    assert(!universe::interrupts::register_irq_handler(2, count_irq, &master_calls));
    assert(!universe::interrupts::register_irq_handler(1, nullptr, &master_calls));
    assert(!universe::interrupts::enable_irq(1));

    assert(universe::interrupts::register_irq_handler(1, count_irq, &master_calls));
    assert(!universe::interrupts::register_irq_handler(1, count_irq, &master_calls));
    assert(universe::interrupts::enable_irq(1));
    assert(universe::interrupts::test_port_value(0x21) == 0xFD);
    dispatch(1);
    assert(master_calls == 1);
    assert(universe::interrupts::test_port_value(0x20) == 0x20);
    assert(universe::interrupts::disable_irq(1));
    assert(universe::interrupts::test_port_value(0x21) == 0xFF);
    assert(universe::interrupts::unregister_irq_handler(1));
    assert(!universe::interrupts::unregister_irq_handler(1));

    uint32_t slave_calls = 0;
    assert(universe::interrupts::register_irq_handler(10, count_irq, &slave_calls));
    assert(universe::interrupts::enable_irq(10));
    assert(universe::interrupts::test_port_value(0xA1) == 0xFB);
    assert(universe::interrupts::test_port_value(0x21) == 0xFB);
    dispatch(10);
    assert(slave_calls == 1);
    assert(universe::interrupts::test_port_value(0xA0) == 0x20);
    assert(universe::interrupts::test_port_value(0x20) == 0x20);
    assert(universe::interrupts::disable_irq(10));
    assert(universe::interrupts::test_port_value(0xA1) == 0xFF);
    assert(universe::interrupts::test_port_value(0x21) == 0xFF);
    assert(universe::interrupts::unregister_irq_handler(10));

    uint32_t timer_calls = 0;
    assert(universe::interrupts::register_irq_handler(0, count_irq, &timer_calls));
    assert(universe::interrupts::enable_timer());
    assert(universe::interrupts::test_cpu_interrupts_enabled());
    assert(universe::interrupts::test_port_value(0x43) == 0x36);
    dispatch(0);
    assert(universe::interrupts::timer_ticks() == 1);
    assert(timer_calls == 1);
    assert(universe::interrupts::unregister_irq_handler(0));
    assert(universe::interrupts::test_port_value(0x21) == 0xFF);

    puts("UniverseOS interrupt controller tests: PASS");
    return 0;
}
