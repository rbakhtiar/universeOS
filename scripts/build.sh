#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "================================"
echo "       universeOS BUILDER"
echo "================================"

REQUIRED=(git make gcc g++ nasm rustc rustup xorriso curl ruby python3)
for tool in "${REQUIRED[@]}"; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "Missing dependency: $tool"
        exit 1
    }
done

echo "[1/20] Installing the freestanding Rust target..."
rustup target add x86_64-unknown-none

echo "[2/20] Preparing Limine..."
if [[ ! -x limine-binary/limine ||
      ! -f limine-binary/limine-bios.sys ||
      ! -f limine-binary/limine-bios-cd.bin ||
      ! -f limine-binary/limine-uefi-cd.bin ]]; then
    if [[ ! -d limine-binary/.git ]]; then
        git clone --depth=1 --branch=v8.x-binary \
            https://github.com/limine-bootloader/limine.git limine-binary
    fi
    make -C limine-binary
fi

echo "[3/20] Running memory-manager tests..."
make test-memory

echo "[4/20] Running virtual-memory manager tests..."
make test-vmm

echo "[5/20] Running process lifecycle tests..."
make test-process

echo "[6/20] Running kernel-heap tests..."
make test-heap

echo "[7/20] Running virtual-filesystem tests..."
make test-vfs

echo "[8/20] Running device-registry tests..."
make test-device

echo "[9/20] Running PCI enumeration tests..."
make test-pci

echo "[10/20] Running block-device layer tests..."
make test-block

echo "[11/20] Running GPT partition-table tests..."
make test-gpt

echo "[12/20] Running RAM-disk driver tests..."
make test-ramdisk

echo "[13/20] Running read-only FAT32 filesystem tests..."
make test-fat32

echo "[14/20] Running interrupt-controller tests..."
make test-interrupts

echo "[15/20] Running cooperative task scheduler tests..."
make test-task

echo "[16/20] Verifying 100-module catalogue..."
make test-module-catalog

echo "[17/20] Testing module dependency runtime..."
make test-module-runtime

echo "[18/20] Building bootable ISO..."
make clean
make all

ISO="build/universeOS.iso"
if [[ ! -s "$ISO" ]]; then
    echo "ISO generation failed: $ISO not found or empty."
    exit 1
fi

echo "[19/20] Preparing release artifact..."
mkdir -p dist
cp "$ISO" dist/UniverseOS.iso

echo "[20/20] Generating and verifying release metadata..."
ruby tools/release/manifest.rb dist/UniverseOS.iso
ruby tools/release/verify.rb

echo
echo "BUILD SUCCESSFUL"
echo "Artifact: dist/UniverseOS.iso"
echo "Manifest: dist/UniverseOS.manifest.json"
