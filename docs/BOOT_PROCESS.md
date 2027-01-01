# Boot Process

UniverseOS currently uses Limine for its x86-64 boot path. Firmware starts Limine, which loads the kernel and supplies boot protocol responses used during early initialization.

Early kernel work includes CPU feature discovery, serial diagnostics, IDT setup, physical-memory allocator initialization, virtual-memory checks, and kernel-heap checks. QEMU CI looks for required serial markers and the final UNIVERSEOS_BOOT_OK marker.

Build the ISO using BUILDING.md. The standard output is build/universeOS.iso.

Example QEMU command:

    qemu-system-x86_64 -machine q35 -m 512M -cdrom build/universeOS.iso -boot d -serial stdio -monitor none

The boot marker confirms the tested initialization path reached that point. It does not prove physical-laptop compatibility or that every device and desktop interaction works.
