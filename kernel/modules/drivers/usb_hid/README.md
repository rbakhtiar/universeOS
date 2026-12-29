# USB HID input

- **Module ID:** `drivers.usb_hid`
- **Subsystem:** Hardware Drivers
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/drivers/usb_hid`
- **Current implementation reference:** Not implemented yet

Keyboard and mouse reports over USB HID.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
