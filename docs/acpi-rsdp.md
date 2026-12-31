# ACPI RSDP discovery

UniverseOS requests the firmware Root System Description Pointer (RSDP)
through Limine. The kernel validates the signature, the ACPI 1.0 checksum,
and (for revision 2 or later) the declared structure length and extended
checksum before accepting the RSDT or XSDT address.

## Address handling

The repository requests Limine base revision 3. Under that protocol revision,
the RSDP response contains a physical address. The HHDM is not guaranteed to
map ACPI reclaimable memory, so the kernel must not blindly dereference
`physical_address + hhdm_offset`.

After the physical and virtual memory managers are initialized, UniverseOS
maps the two physical pages that can contain the bounded RSDP structure at a
reserved, read-only, non-executable kernel virtual address. This mapping is
kept available for subsequent ACPI table work.

## Current scope

Implemented:
- Limine RSDP discovery.
- Signature and legacy checksum validation.
- ACPI 2.0+ length validation (36 bytes through 4 KiB).
- Extended checksum validation.
- RSDT/XSDT root pointer extraction.
- Read-only mapping of the physical RSDP pages.
- Host tests for valid ACPI 1.0/2.0+ structures and malformed signatures,
  checksums, lengths, and null pointers.

Not yet implemented:
- Parsing RSDT/XSDT entries and validating referenced SDT headers/checksums.
- MADT parsing and processor / I/O APIC topology discovery.
- LAPIC/IOAPIC MMIO mapping and interrupt routing.

The presence of a validated RSDP does not mean APIC support or general ACPI
power-management support is complete.
