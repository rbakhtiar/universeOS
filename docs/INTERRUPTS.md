# Interrupts and Exceptions

## IDT and exceptions
The kernel installs an IDT with fatal diagnostic stubs for the 32 architecturally defined exception vectors. These provide diagnostics, not a complete recoverable exception-handling system.

## External interrupts
The APIC stage discovers MADT topology and maps local APIC and I/O APIC MMIO windows. It enables the local APIC spurious vector and masks every I/O APIC input. Legacy PIC/PIT remains the active IRQ/timer path.

I/O APIC routing and APIC timer delivery are not enabled. Discovery and MMIO mapping alone do not demonstrate working APIC interrupt delivery.

## Future work
Implement and test interrupt-controller setup, individual IRQ routes, timer delivery, end-of-interrupt handling, interrupt-safe synchronization, and unexpected-vector handling.
