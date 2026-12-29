# ICMP diagnostics

- **Module ID:** `network.icmp`
- **Subsystem:** Networking
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/network/icmp`
- **Current implementation reference:** Not implemented yet

Ping, error reporting, and path MTU support.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
