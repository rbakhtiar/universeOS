# Interrupt Routing

## Current exception handling

The kernel installs an IDT with fatal diagnostic stubs for the 32 architecturally defined x86 exception vectors. These stubs provide diagnostics; they are not a complete recoverable exception-handling system.

## Current external interrupt path

The APIC-related code currently:

- Discovers interrupt-controller topology from the ACPI MADT.
- Maps local APIC and I/O APIC MMIO windows with cache controls.
- Enables the local APIC spurious-interrupt vector.
- Masks every I/O APIC input.

The legacy PIC/PIT remains the active IRQ/timer path. I/O APIC interrupt routing and APIC timer delivery are not enabled. Discovering and mapping an APIC does not prove that device interrupts are being delivered through it.

## Routing concepts

An I/O APIC redirection entry associates an external interrupt input with a destination and vector. Correct setup must account for the MADT interrupt-source overrides, polarity, trigger mode, destination APIC ID, vector allocation, masking, and end-of-interrupt handling.

Do not unmask an input until its handler is installed and the route has been validated. Incorrect routing can cause interrupt storms, lost interrupts, or kernel hangs.

## Safe implementation sequence

1. Define a vector allocation policy and reserve exception/software vectors.
2. Parse and validate MADT interrupt-source overrides.
3. Install a real handler before enabling its route.
4. Configure one test route with the correct polarity and trigger mode.
5. Verify delivery and end-of-interrupt handling in QEMU.
6. Add negative tests for invalid vectors and malformed firmware data.
7. Add an APIC timer only after interrupt delivery is reliable.
8. Consider SMP delivery and synchronization only with suitable locking and per-CPU state.

## Verification boundary

Record the QEMU machine type, firmware configuration, serial diagnostics, vector, and route details for each test. Keep the I/O APIC inputs masked unless a specific route has been implemented and tested. Physical hardware requires separate validation.
