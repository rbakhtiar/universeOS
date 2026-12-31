# Legacy timer and interrupt bring-up

UniverseOS installs IDT gates for the 32 architectural exceptions and the
16 vectors reserved for a remapped pair of legacy 8259 PICs.

The first interrupt-driven device is the PIT channel-0 timer:

- The master PIC is remapped to vectors 32-39 and the slave PIC to 40-47.
- Only master IRQ0 is unmasked. All other legacy device IRQs remain masked.
- PIT channel 0 is configured for approximately 100 Hz.
- The IRQ entry assembly preserves all general-purpose registers, maintains
  x86-64 System V stack alignment for the C++ handler, and returns with
  `iretq`.
- The handler tracks each real IRQ line and increments a monotonic tick count
  for IRQ0.
- Spurious IRQ7 and IRQ15 deliveries are detected by reading the PIC in-service
  register. A spurious IRQ7 receives no EOI; a spurious IRQ15 receives an EOI
  only on the master PIC.
- Real slave-PIC interrupts receive EOI on the slave before the master.
- Kernel C++ is compiled with `-mgeneral-regs-only` so asynchronous timer
  entry cannot corrupt compiler-managed SIMD/x87 state.

The timer self-test requires at least three actual IRQ0 deliveries. Diagnostic
APIs expose per-IRQ delivery counts and the number of spurious IRQ7/IRQ15
events. Out-of-range IRQ counter requests safely return zero.

CI requires the timer self-test marker during QEMU boots at 128 MiB, 512 MiB,
and 2 GiB.

## Current limits

This remains a single-core legacy PIC/PIT bring-up, not a complete interrupt
or scheduler implementation. There is no APIC/IOAPIC routing, SMP support,
per-CPU interrupt stack, task switching, preemption, keyboard IRQ handling,
or device-driver IRQ enablement. All IRQ lines except IRQ0 stay masked.
The PIT rate is approximate and is not a precision time source. Physical
laptop and firmware testing is still required.
