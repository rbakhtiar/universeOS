# Boot Failures and Troubleshooting

This guide covers the current Limine-bootable x86-64 prototype. Error symptoms can have several causes; use serial output and the exact build configuration before changing code.

## Start with a clean build

From the repository root:

```sh
make clean
make
```

Check that the expected ISO exists:

```sh
test -s build/universeOS.iso
```

The build verifies the kernel ELF architecture and inspects the ISO boot catalog. A successful build does not by itself prove the kernel boots.

## Boot in QEMU with serial output

```sh
qemu-system-x86_64 \
  -machine q35 \
  -m 512M \
  -cdrom build/universeOS.iso \
  -boot d \
  -serial stdio \
  -monitor none
```

Look for the final serial marker:

```text
UNIVERSEOS_BOOT_OK
```

The CI workflow also expects markers for CPU discovery, IDT installation, physical-memory, virtual-memory, and heap self-tests.

## Common diagnostic cases

| Symptom | Checks |
| --- | --- |
| ISO is missing | Confirm the build completed and inspect the first compiler/tool error. |
| Limine files are reported missing | Check that the matching Limine binary files and executable are present in `limine-binary/`. |
| Kernel does not reach the final marker | Capture the complete serial log and identify the last successful initialization marker. |
| Physical-memory self-test fails | Review the Limine memory map parsing, allocator bounds, and allocation/release diagnostics. |
| Virtual-memory self-test fails | Review page-table entry validity, mapping conflicts, address alignment, and translation results. |
| Heap self-test fails | Check page allocation, requested sizes, zeroing, and matching deallocation sizes. |
| Desktop appears blank or incorrect | Check framebuffer dimensions, pitch, pixel format/channel masks, and QEMU display settings. |
| Keyboard or mouse does not respond | Check that the virtual machine exposes a compatible PS/2 device; current input support is basic polling. |

These are diagnostic directions, not claims that each listed cause has been observed.

## Information to include in a bug report

- Commit hash and build command.
- Host OS and compiler/tool versions.
- QEMU version, machine type, and guest RAM size.
- Exact command used to boot the ISO.
- Full serial log, including the last successful marker.
- Expected behaviour and actual behaviour.
- Whether the issue reproduces from a clean build.

For physical-device failures, also record the exact model, firmware/BIOS version, CPU, memory configuration, and attached peripherals. Do not test experimental builds on disks containing important data.
