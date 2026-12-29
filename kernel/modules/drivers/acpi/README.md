# ACPI tables

- **Module ID:** `drivers.acpi`
- **Subsystem:** Hardware Drivers
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/drivers/acpi`
- **Current implementation reference:** Not implemented yet

RSDP/RSDT/XSDT discovery and hardware description parsing.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
