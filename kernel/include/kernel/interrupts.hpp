#pragma once

#include <stdint.h>

namespace universe::interrupts {

using IrqHandler = void (*)(void* context);

/* Installs exception and remapped PIC IRQ gates. Leaves hardware IRQs masked. */
bool initialize();

/* Register a callback before enabling its legacy PIC IRQ line. */
bool register_irq_handler(uint8_t irq, IrqHandler handler, void* context);
bool unregister_irq_handler(uint8_t irq);
bool enable_irq(uint8_t irq);
bool disable_irq(uint8_t irq);

/* Programs the PIT at 100 Hz, enables IRQ0, and enables CPU interrupts.
   An IRQ0 callback must be registered first. */
bool enable_timer();
uint64_t timer_ticks();

#ifdef UNIVERSE_INTERRUPT_TEST
uint8_t test_port_value(uint16_t port);
bool test_cpu_interrupts_enabled();
#endif

}
