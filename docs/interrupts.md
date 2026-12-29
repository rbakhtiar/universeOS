# Interrupt controller and IRQ registration

UniverseOS installs exception gates and remaps the legacy 8259 PIC to vectors
32–47. All hardware IRQs start masked. Drivers register a callback for a
specific IRQ before enabling its line; IRQ2 is reserved for the PIC cascade.
The API supports registering and unregistering callbacks and explicitly
enabling/disabling master- and slave-PIC lines. Enabling a slave IRQ also
unmasks the master cascade line, and masking the last enabled slave IRQ masks
the cascade again.

The PIT is programmed at 100 Hz. The timer setup now requires a registered
IRQ0 callback, enables that line through the same PIC-mask API, and then enables
CPU interrupts. The IRQ dispatcher increments the kernel tick count, invokes
the registered callback, and sends the correct EOI to the slave (when needed)
and master PIC.

IRQ callbacks execute in interrupt context. They must be short and bounded:
do not block, yield, perform filesystem operations, or allocate memory from
them. This code is still a single-core legacy-PIC implementation. It does not
yet provide APIC/IOAPIC routing, MSI/MSI-X, SMP-safe registration locks, nested
interrupt policy, or interrupt-stack switching.

Host tests replace privileged port I/O, IDT loading, and IF manipulation with
test shims. They cover IDT initialization, registration validation, duplicate
handlers, master/slave unmasking and masking, callback dispatch, EOI ordering,
and PIT timer callback integration.
