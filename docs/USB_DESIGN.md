# USB Support Design

## Status

**Planning stage.** UniverseOS currently has basic PS/2 keyboard and mouse polling. It does not yet have a USB host-controller driver, USB HID support, or USB mass-storage support. This document describes a proposed implementation sequence, not existing functionality.

## Initial target

Start with one explicitly configured QEMU x86-64 machine and one USB host-controller model. Record the QEMU version and controller configuration in the test instructions. Do not claim generic USB support from a single controller implementation.

## Architecture sequence

1. **PCI discovery:** enumerate PCI functions, identify USB host-controller class codes, validate BAR sizes and resource ranges, and avoid touching unknown devices.
2. **Controller selection:** choose one controller supported by the QEMU test setup. Document its specification revision, register layout, DMA requirements, and reset sequence.
3. **Host-controller foundation:** map controller registers safely; implement reset, initialization, command/event or transfer rings as required by the selected controller; validate DMA addresses and buffer lifetimes.
4. **USB enumeration:** implement port status handling, reset, device/address assignment, descriptor reads, configuration selection, and bounded control transfers.
5. **HID keyboard:** parse configuration/interface/endpoint descriptors, support a deliberately limited HID boot-keyboard profile first, and translate reports into the existing input event model.
6. **HID mouse:** support a documented boot-mouse profile, validate report lengths, and translate relative movement and buttons into the desktop input model.
7. **USB mass storage later:** after reliable bulk transfers exist, consider USB Mass Storage Bulk-Only Transport and SCSI transparent command support. Integrate it through the existing block-device API rather than bypassing storage layers.

## Safety and reliability requirements

- Validate all descriptor lengths, offsets, endpoint values, packet sizes, and arithmetic before use.
- Bound every wait and transfer; handle controller timeouts, stalls, resets, disconnects, and unsupported descriptors.
- Enforce DMA alignment, addressability, ownership, and buffer lifetime rules.
- Keep interrupt handlers short and defer lengthy work to a safe context.
- Do not access arbitrary physical memory based on untrusted device-provided values.
- Begin with emulator-only disposable devices. Do not test experimental storage writes against USB drives containing important data.

## Tests and acceptance criteria

- PCI enumeration identifies the configured QEMU controller without misidentifying unrelated devices.
- Controller initialization either succeeds or reports a bounded, diagnosable failure.
- Device enumeration handles valid devices and malformed descriptors without out-of-bounds access.
- HID keyboard and mouse events are visible to the existing input layer.
- Disconnects and stalled transfers do not hang the kernel.
- USB storage is a separate later milestone and must pass block-device and filesystem persistence tests before desktop integration.

## Non-goals

This plan does not promise support for every USB controller, USB 3.x feature, hubs, arbitrary HID devices, hot-plug reliability, USB storage, or physical laptop compatibility.
