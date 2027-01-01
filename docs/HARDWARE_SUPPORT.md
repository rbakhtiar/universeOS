# Hardware Support

## Current validated target

| Platform | Status | Evidence |
| --- | --- | --- |
| QEMU q35, x86-64, BIOS boot | Validated by CI boot smoke test | ISO boots and required serial self-test markers are observed |
| Physical x86-64 laptops / industrial PCs | Not qualified | Device-specific testing required |
| ARM / AArch64 boards | Not ported or validated | No compatibility claim |
| Named OEM models | Not qualified unless listed with test evidence | No model-specific claim |

## QEMU test coverage
CI boots the ISO with 128 MiB, 512 MiB, and 2 GiB of guest RAM. It checks CPU discovery, IDT installation, physical allocator, virtual-memory and heap self-test markers, and the final boot marker. It does not validate physical devices, interactive mouse behaviour, power management, or real OEM peripherals.

## Recording a hardware test
Record manufacturer and exact model, CPU/chipset, firmware version and boot mode, RAM, graphics, storage controller and drive, peripherals, test date, UniverseOS commit/release, procedure, logs, and working/unsupported/untested features.

A device should only be called supported after testing that exact model and documenting the results. Similar model names or shared CPU families are not sufficient evidence.
