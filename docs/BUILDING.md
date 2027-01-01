# Building UniverseOS

The documented build environment is Debian/Ubuntu-based on x86-64. Install the toolchain and utilities listed in the root README, including GCC/G++, NASM, xorriso, mtools, curl, git, make, and QEMU. Install Rust with rustup and add the x86_64-unknown-none target.

Fetch the matching Limine binary branch and build its utility:

    git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1 limine-binary
    make -C limine-binary

Build and verify from the repository root:

    make clean
    make

The generated ISO is build/universeOS.iso. The default Make target runs verification after building.

For the release wrapper, including dependency checks, packaging, SHA-256 manifest generation, and integrity verification:

    bash scripts/build.sh

The wrapper writes the verified ISO and manifest to dist/. Run release-manifest regression tests with:

    ruby tools/release/test_release.rb

See the root README for the latest exact requirements and commands.
