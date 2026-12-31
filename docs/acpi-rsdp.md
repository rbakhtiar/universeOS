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
maps the RSDP and selected root table into a reserved kernel virtual range.
The mappings are read-only and non-executable when NX is supported. Root
table mappings are bounded to a maximum declared size of 1 MiB.

## Implemented validation

- RSDP signature, legacy checksum, revision, length and extended checksum.
- Generic System Description Table (SDT) header length and checksum.
- XSDT/RSDT signatures and entry-array alignment.
- 64-bit XSDT and 32-bit RSDT physical-address extraction.
- Bounds checks for mapped length, entry count and entry index.
- Rejection of null root-table entries and malformed table payloads.
- Boot-time mapping and validation of the selected XSDT/RSDT.
- QEMU CI requires successful RSDP and root-table validation at 128 MiB,
  512 MiB and 2 GiB RAM configurations.

The host-side ACPI test suite covers valid ACPI 1.0/2.0+ RSDPs, valid XSDT and
RSDT fixtures, malformed signatures, bad checksums, invalid lengths, partial
entry payloads, short buffers, out-of-range indices and null entries.

## Not yet implemented

- Runtime enumeration of referenced tables and boot-time MADT discovery.
- Host-tested MADT parsing for processor LAPIC, I/O APIC, interrupt source override, LAPIC NMI, LAPIC address override, x2APIC and x2APIC NMI records.
- LAPIC/IOAPIC MMIO mapping, APIC activation and interrupt routing.
- General ACPI power management (FADT/DSDT/SSDT), sleep states, or battery data.

A validated root table does not mean APIC support or general ACPI
power-management support is complete.

The MADT parser validates the APIC SDT checksum and fixed header, checks each variable-length record before reading it, enforces specification-defined lengths for recognized record types, and skips unknown record types safely. It reports topology data but does not enable APIC hardware.
