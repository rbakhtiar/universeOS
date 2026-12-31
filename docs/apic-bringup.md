# x86 APIC bring-up

UniverseOS currently discovers the ACPI MADT from the validated RSDT/XSDT,
maps the MADT read-only, and parses its processor, I/O APIC and interrupt
source override records.

The xAPIC bring-up path:

1. Requires CPUID APIC and MSR support and rejects an already-enabled x2APIC
   mode rather than treating x2APIC registers as MMIO.
2. Maps each MADT I/O APIC page and the local APIC page with write-through and
   cache-disable flags.
3. Reads each I/O APIC version register and masks every advertised redirection
   input before enabling the local APIC.
4. Sets the local APIC task priority to zero, masks timer/thermal/performance/LINT1/error LVT sources, configures LINT0
   for ExtINT delivery from the legacy 8259 PIC, and enables the spurious
   vector at 0xFF.
5. Uses a dedicated IDT gate and a no-EOI spurious interrupt return stub.

## Deliberate safety boundary

No I/O APIC redirection entry is unmasked, no device IRQ is routed through the
I/O APIC, and the APIC timer is not programmed. The existing remapped 8259 PIC
and PIT remain the active IRQ/timer path. This lets the kernel verify controller
discovery and MMIO access without claiming a complete interrupt migration.

Remaining work includes IOAPIC polarity/trigger-aware routing from MADT
interrupt-source overrides, a real APIC timer, EOI handling for APIC device
interrupts, PIC shutdown after migration, SMP startup and physical-hardware
validation.
