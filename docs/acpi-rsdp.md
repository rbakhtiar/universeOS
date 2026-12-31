# ACPI discovery and table validation

UniverseOS requests the firmware RSDP through Limine and validates its signature,
checksums, revision and root-table address. It maps the selected RSDT/XSDT into
a reserved read-only, NX-when-supported virtual range; ACPI reclaimable memory
is not assumed to be covered by the HHDM.

## Implemented parser coverage

- RSDP legacy and extended validation.
- Generic SDT length and checksum validation (maximum 1 MiB).
- XSDT/RSDT signatures, entry alignment, bounds and physical-address reads.
- MADT (APIC signature) fixed header and variable-length record parsing.
- Processor Local APIC (type 0) and x2APIC (type 9) records.
- I/O APIC (type 1), interrupt source overrides (type 2), Local APIC NMI
  (type 4), Local APIC address override (type 5), and x2APIC NMI (type 10).
- Unknown MADT record types are skipped only after validating their lengths.
- Bounded output arrays and rejection of malformed, truncated, undersized,
  zero-length and over-capacity known records.
- Host-side tests cover valid and invalid RSDP, SDT, root-table and MADT data.

## Important limitations

This change adds a bounded MADT parser only. It does not yet enumerate and map
the MADT from firmware at boot, enable the local APIC, map/configure I/O APICs,
route interrupts, or remove the legacy PIC/PIT fallback. Those require separate
MMIO mapping/cache policy, interrupt-controller programming and QEMU/hardware
validation. ACPI power management (FADT/DSDT/SSDT), sleep states and battery
support are not implemented by this parser.
