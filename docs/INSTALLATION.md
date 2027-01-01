# Installation and Booting

## Supported evaluation path
The documented and CI-validated target is QEMU q35 on x86-64. Physical laptop and single-board-computer installation is not qualified.

Build the ISO using BUILDING.md. The normal build produces build/universeOS.iso.

Boot in QEMU:

    qemu-system-x86_64 -machine q35 -m 512M -cdrom build/universeOS.iso -boot d -serial stdio -monitor none

## Physical devices
Do not install or rely on UniverseOS on a physical device unless you understand the risks and have confirmed its boot mode, firmware settings, storage layout, and recovery method. Back up important data before experimental boot or installation attempts.

This document does not claim that an installer, disk partitioner, persistent filesystem, or safe upgrade mechanism is available.
