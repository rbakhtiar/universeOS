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
    make

The bootable ISO is written to build/universeOS.iso.

## Notes

The script expects network access the first time it needs to clone Limine or
download the Limine protocol header. Keep the Limine binary distribution and
header versions compatible.
