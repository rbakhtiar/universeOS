# Hardware evaluation and porting checklist

This document describes the information needed to assess UniverseOS for a manufacturer's device. It is a discovery checklist, not a statement that the listed hardware is already supported.

## 1. Identify one target device

Please provide:

- Manufacturer, exact product model, hardware revision and intended product use.
- CPU/SoC model, architecture (x86-64 or ARM/AArch64), chipset and board revision.
- Memory configuration, storage controller and supported storage devices.
- Display controller, panel interface, resolution, touch controller and input devices.
- Ethernet, Wi-Fi, Bluetooth, audio, camera, serial, GPIO and other required peripherals.

## 2. Boot and firmware information

- UEFI/BIOS version, boot mode and boot-device selection requirements.
- Existing bootloader, firmware settings and Secure Boot policy.
- Memory map and any reserved or device-specific memory regions.
- ACPI tables on x86 platforms or the relevant device tree on ARM platforms.
- Required firmware blobs, microcode, signing keys or vendor-only components, including their licensing terms.

## 3. Vendor engineering resources

- Existing board support package (BSP) and supported kernel version.
- Kernel source tree, patches, device tree sources and build instructions, where available.
- Driver source or binary modules and the licences governing their use.
- SDK, hardware programming guides, datasheets and reference configurations.
- Known operating-system limitations and any mandatory vendor services.

## 4. Evaluation access

Where available and agreed:

- A development unit with permission to modify its boot media.
- UART/serial console access and documented recovery procedure.
- JTAG or other debugging access if permitted.
- A way to restore the original factory image.
- Engineering contact for boot, firmware, board and peripheral questions.

## 5. Proposed evaluation sequence

1. **Discovery:** select one model and clarify its use case, architecture and required features.
2. **Feasibility:** inspect the boot chain, BSP, drivers, licensing and peripheral support.
3. **Scope:** agree on deliverables, access, responsibilities, milestones and commercial terms.
4. **Implementation:** perform the platform-specific port or adaptation work.
5. **Validation:** test boot, storage, input, display, networking, power behavior and required workflows on the actual device; record supported and unsupported functions.

No compatibility statement should be made before testing the selected device. UniverseOS currently has a QEMU-validated x86-64 boot path; physical device and ARM/AArch64 support remain to be evaluated.
