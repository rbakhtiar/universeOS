#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "================================"
echo "       universeOS BUILDER"
echo "================================"

REQUIRED=(git make gcc g++ nasm rustc rustup xorriso curl ruby)
for tool in "${REQUIRED[@]}"; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "Missing dependency: $tool"
        exit 1
    }
done

echo "[1/9] Installing the freestanding Rust target..."
rustup target add x86_64-unknown-none

echo "[2/9] Preparing Limine..."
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

echo "[3/9] Running memory-manager tests..."
make test-memory

echo "[4/9] Running kernel-heap tests..."
make test-heap

echo "[5/9] Running virtual-filesystem tests..."
make test-vfs

echo "[6/9] Running device-registry tests..."
make test-device

echo "[7/9] Building bootable ISO..."
make clean
make all

ISO="build/universeOS.iso"
if [[ ! -s "$ISO" ]]; then
    echo "ISO generation failed: $ISO not found or empty."
    exit 1
fi

echo "[8/9] Preparing release artifact..."
mkdir -p dist
cp "$ISO" dist/UniverseOS.iso

echo "[9/9] Generating and verifying release metadata..."
ruby tools/release/manifest.rb dist/UniverseOS.iso
ruby tools/release/verify.rb

echo
echo "BUILD SUCCESSFUL"
echo "Artifact: dist/UniverseOS.iso"
echo "Manifest: dist/UniverseOS.manifest.json"
