# Building UniverseOS

## Requirements

The supported build path currently targets x86-64 and uses:

- GCC and G++
- NASM
- Rust with the x86_64-unknown-none target
- GNU Make
- xorriso
- curl and Git
- Ruby (for release metadata)

On a rustup-managed installation, add the freestanding target with:

    rustup target add x86_64-unknown-none

## Build

From the repository root:

    ./scripts/check-env.sh
    ./scripts/build.sh

The build script runs the physical page allocator's host tests, prepares the
Limine v8.x binary distribution when needed, builds the kernel ISO, copies the
ISO to dist/UniverseOS.iso, and generates and verifies its SHA-256 manifest.

## Manual commands

    make test-memory
    make test-heap
    make test-vfs
    make test-device
    make

The bootable ISO is written to build/universeOS.iso.

## Notes

The script expects network access the first time it needs to clone Limine or
download the Limine protocol header. Keep the Limine binary distribution and
header versions compatible.

## QEMU boot smoke test

After `./scripts/build.sh`, run:

    ./scripts/boot-smoke-test.sh

The smoke test boots the BIOS ISO under QEMU TCG and checks the COM1 serial log for IDT and physical-memory initialization. The guest is stopped by a timeout because the kernel intentionally runs indefinitely. This is a startup smoke test, not a hardware compatibility or full functional test.

## Module catalogue

The kernel tree includes 100 subsystem module folders under `kernel/modules/`. Check their state and source links in `docs/module-map.md`. The catalogue is built into the kernel and verified by:

    make test-module-catalog

This target runs `scripts/verify-module-tree.py` to verify all 100 physical module folders and then compiles/runs the descriptor catalogue test.

A passing catalogue test confirms metadata consistency only; it does not imply all listed subsystems are implemented.

## Module runtime tests

The build runs `make test-module-runtime`. These tests verify dependency
ordering, idempotent startup, planned-module rejection, failure propagation,
cycle detection, and dependency-safe shutdown. The QEMU boot test also checks
that the ten linked module implementations complete their self-tests.
