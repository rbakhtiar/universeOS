# PCI enumeration

- **Module ID:** `drivers.pci`
- **Subsystem:** Hardware Drivers
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/drivers/pci`
- **Implementation:** `kernel/pci.c`

UniverseOS now performs boot-time PCI configuration-space enumeration and
records common identification fields, BAR register values, and legacy interrupt
pin/line information. This module is experimental: discovery is implemented,
but resource assignment, PCIe capabilities, bus mastering, MSI/MSI-X, and
device-specific storage/network drivers are not.

## Validation

The host PCI tests use an injected mock configuration-space reader. The full
kernel build and QEMU boot test verify that the new code links into the image.
