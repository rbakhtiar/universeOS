# UniverseOS

UniverseOS is an early-stage x86-64 operating-system prototype developed by Raven Software. The project is being used to build and validate a reusable foundation that can be evaluated and adapted for a specific hardware partner after the target device and project scope are agreed.

**Current status:** the repository builds a Limine-bootable x86-64 ISO, and the current CI pipeline successfully boots that ISO in a QEMU virtual machine and observes the kernel's serial boot marker. This is a virtual-machine test, not a claim of compatibility with any physical laptop, SBC, POS terminal, or ARM platform.

## Current implementation

The current kernel includes:

- Limine-based x86-64 boot entry and a freestanding C++20 kernel.
- Framebuffer initialization and a basic graphical desktop/window demonstration.
- Basic PS/2 keyboard and mouse polling. Left and right Shift modifiers are tracked independently.
- A conventional arrow pointer with a dark outline and restrained gold detail.
- A 16 × 20 arrow pointer with save-under rendering; ordinary mouse movement updates only the pointer rectangle.
- Window save-under rendering with coalesced motion updates, so a batch of mouse packets does not repeatedly repaint the window.
- PS/2 mouse initialization that checks device acknowledgements and retries explicit resend requests.
- Bounded input polling, preventing a continuously busy controller from monopolizing the kernel loop.
- Framebuffer channel conversion based on the masks reported by Limine, rather than assuming one fixed RGB/BGR byte order.
- Framebuffer rectangle fills clip using widened coordinates, reject overlapping channel masks, and convert each fill color once per scanline operation.
- Release manifests are checked for safe artifact names and well-formed SHA-256 digests before integrity verification.
- A dark navy and muted-gold desktop palette with a small raven mark in the top bar.
- A small `no_std` Rust helper component.
- A Limine memory-map-backed physical page-frame allocator (4 KiB frames, bitmap-managed, up to 32 GiB address range).
- A boot-time allocator self-test covering allocation, uniqueness, alignment and release of three physical frames.
- COM1 serial diagnostics, including allocator statistics and the `UNIVERSEOS_BOOT_OK` marker used by CI.
- A build target that verifies the kernel is ELF64 x86-64 and checks the ISO boot catalog.

## Compatibility status

| Target | Status |
| --- | --- |
| QEMU q35, x86-64, BIOS boot | **Validated by CI boot smoke test** |
| Physical x86-64 laptops / industrial PCs | Not yet qualified; requires device-specific evaluation |
| ARM / AArch64 boards, including Rockchip | Not yet ported or validated |
| Any named OEM model | No compatibility claim until tested on that exact model |

The successful QEMU test verifies that the current x86-64 ISO initializes the physical page-frame allocator, passes its alignment/uniqueness/allocation/release checks (including rejection of invalid and duplicate frees), and reaches the kernel initialization marker in the CI virtual machine. The allocator returns physical addresses only; virtual mapping, a kernel heap, SMP-safe locking and full virtual-memory management are not yet implemented. The test does not validate every peripheral, sleep state, firmware configuration, installation flow, or production workload.

## Build requirements

On a Debian/Ubuntu-based x86-64 build host, install:

```sh
sudo apt-get update
sudo apt-get install -y build-essential gcc g++ nasm xorriso mtools curl git make qemu-system-x86
```

Install Rust using rustup and add the freestanding target:

```sh
rustup toolchain install stable
rustup target add x86_64-unknown-none
```

Fetch the matching Limine binary branch and build its utility:

```sh
git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1 limine-binary
make -C limine-binary
```

Build and verify UniverseOS directly:

```sh
make clean
make
```

The generated ISO is `build/universeOS.iso`. The default `make` target runs the `verify` target after building the image.

To run the complete release wrapper, including dependency checks, ISO packaging, SHA-256 manifest generation and integrity verification:

```sh
bash scripts/build.sh
```

The release wrapper uses the same GCC/G++/NASM/Rust toolchain as the Makefile and writes the verified ISO and manifest to `dist/`.

Run the release-manifest regression tests independently:

```sh
ruby tools/release/test_release.rb
```

These tests verify that a valid release passes, while a modified ISO, path-traversal artifact name, or malformed SHA-256 value is rejected.

## Run in QEMU

To boot the ISO in a graphical QEMU window while viewing COM1 diagnostics in the terminal:

```sh
qemu-system-x86_64 \
  -machine q35 \
  -m 512M \
  -cdrom build/universeOS.iso \
  -boot d \
  -serial stdio \
  -monitor none
```

A successful kernel initialization prints:

```text
UNIVERSEOS_BOOT_OK
```

## Continuous integration

The GitHub Actions workflow builds the kernel and ISO, verifies the ELF and ISO boot catalog, and runs a QEMU boot smoke test. The latest verified run on 30 December 2026 is [Build UniverseOS run #214](https://github.com/rbakhtiar/universeOS/actions/runs/52714534503). It built and verified the x86-64 image, booted it in QEMU, required the physical memory allocator self-test marker and uploaded the `universeOS-ISO` artifact. This confirms the kernel builds and boots in QEMU; interactive mouse behavior still needs a hands-on test in the graphical emulator and on the selected physical device.

## Engineering boundaries and next work

UniverseOS is not a production-ready general-purpose operating system. The current verified target is QEMU x86-64. Before a device-specific release, the project needs a selected target board and engineering review of its boot firmware, memory map, SoC/chipset, buses, peripherals, vendor BSP and driver availability.

The next engineering stages include robust exception/interrupt handling, memory and device discovery, storage and USB support, network interfaces, graphics and input drivers, ACPI and power-management work, secure update/installation flows, and systematic testing on the actual target device. Priorities depend on the selected hardware and product requirements.

For the device information needed to scope a port, see [HARDWARE_PORTING.md](HARDWARE_PORTING.md).

## Project reference

- Raven Software developer profile: https://github.com/rbakhtiar
- UniverseOS repository: https://github.com/rbakhtiar/universeOS
