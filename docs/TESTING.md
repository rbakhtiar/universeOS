# Testing

## Automated checks
The repository's GitHub Actions workflow builds the kernel and ISO, verifies the ELF and ISO boot catalog, boots the image in QEMU, and requires serial markers for IDT installation, physical-memory, virtual-memory and heap self-tests, followed by UNIVERSEOS_BOOT_OK.

The QEMU smoke test runs with 128 MiB, 512 MiB, and 2 GiB of guest RAM.

## Release-manifest tests
Run:

    ruby tools/release/test_release.rb

These tests check valid releases and reject a modified ISO, unsafe artifact names, and malformed SHA-256 values.

## Manual and hardware testing
Interactive mouse behaviour and desktop applications require manual observation; the current CI smoke test does not validate them. A QEMU pass is not physical-hardware qualification. Record the QEMU version, machine type, memory size, steps, expected/actual result, and serial output. For physical tests, record the exact device and firmware details.

Never mark a feature fully supported based only on compilation. Distinguish build checks, self-tests, emulator tests, and physical-device tests.
