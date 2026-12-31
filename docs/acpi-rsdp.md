# ACPI discovery and table validation

UniverseOS requests the firmware Root System Description Pointer (RSDP)
through Limine. It validates the signature, the ACPI 1.0 checksum, and (for
revision 2 or later) the declared structure length and extended checksum
before accepting the RSDT or XSDT address.

## Address handling

The repository requests Limine base revision 3. Under that protocol revision,
the RSDP response contains a physical address. The HHDM is not guaranteed to
map ACPI reclaimable memory, so the kernel must not blindly dereference
`physical_address + hhdm_offset`.

After the physical and virtual memory managers are initialized, UniverseOS
maps the two physical pages that can contain the bounded RSDP structure at a
reserved, read-only, non-executable kernel virtual address. This mapping is
kept available for subsequent ACPI table work.

## Validated parser capabilities

The ACPI parser now provides host-testable validation for:
- RSDP signature, legacy checksum, revision, length and extended checksum.
- Generic System Description Table (SDT) header length and checksum.
- XSDT and RSDT signatures and entry-array alignment.
- 64-bit XSDT and 32-bit RSDT physical-address extraction.
- Bounds checks for mapped length, entry count and entry index.
- Rejection of null root-table entries and malformed table payloads.

SDT parsing is currently a parser capability with host-side coverage. The
kernel has not yet mapped and enumerated the XSDT/RSDT entries at boot.

## Not yet implemented

- Runtime XSDT/RSDT enumeration and referenced-table discovery.
- MADT parsing and processor / I/O APIC topology discovery.
- LAPIC/IOAPIC MMIO mapping and interrupt routing.
- General ACPI power management (FADT/DSDT/SSDT), sleep states, or battery data.

A validated RSDP does not mean APIC support or general ACPI power-management
support is complete.
