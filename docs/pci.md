# PCI configuration-space enumeration

The PCI subsystem scans conventional PCI configuration mechanism #1 through
ports 0xCF8 and 0xCFC. It walks all bus numbers, handles multi-function devices,
and records vendor/device IDs, class/subclass/programming interface, revision,
header type, BAR register values, and interrupt pin/line.

The discovery API also decodes the base address and type of I/O, 32-bit memory,
and 64-bit memory BARs. It recognizes the upper slot consumed by a 64-bit BAR
and refuses to report it as a separate resource. It deliberately does not
probe BAR sizes or assign resources.

This is still discovery only. It does not enable bus mastering, configure
MSI/MSI-X, enumerate PCI Express extended capabilities, or provide
storage/network drivers. Drivers must validate and map resources before use.

Host tests replace configuration-space reads with a deterministic mock bus.
They cover absent devices, multi-function devices, IDs/class fields, BAR and
interrupt values, table refresh, and invalid lookup arguments.
