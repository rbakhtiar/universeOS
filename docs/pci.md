# PCI configuration-space enumeration

The PCI subsystem scans conventional PCI configuration mechanism #1 through
ports 0xCF8 and 0xCFC. It walks all bus numbers, handles multi-function devices,
and records vendor/device IDs, class/subclass/programming interface, revision,
header type, BAR register values, and interrupt pin/line.

This is discovery only. It does not size or assign BARs, enable bus mastering,
configure MSI/MSI-X, enumerate PCI Express extended capabilities, or provide
storage/network drivers. BAR values are reported as found; drivers must
validate and map resources before use.

Host tests replace configuration-space reads with a deterministic mock bus.
They cover absent devices, multi-function devices, IDs/class fields, BAR and
interrupt values, table refresh, and invalid lookup arguments.
