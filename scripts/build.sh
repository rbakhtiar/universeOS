#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "================================"
echo "       universeOS BUILDER"
echo "================================"

bash scripts/check-env.sh

echo "[1/4] Preparing clean build..."
rm -rf dist
mkdir -p dist
make clean

echo "[2/4] Building kernel and bootable ISO..."
make all

ISO="build/universeOS.iso"
if [[ ! -s "$ISO" ]]; then
    echo "ERROR: expected ISO was not produced at $ISO"
    exit 1
fi

echo "[3/4] Packaging release artifact..."
cp "$ISO" dist/UniverseOS.iso
ruby tools/release/manifest.rb dist/UniverseOS.iso

echo "[4/4] Verifying release integrity..."
ruby tools/release/verify.rb

echo
echo "BUILD SUCCESSFUL"
echo "ISO:      dist/UniverseOS.iso"
echo "Manifest: dist/UniverseOS.manifest.json"
