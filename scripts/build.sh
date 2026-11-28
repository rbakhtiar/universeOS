
#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

cd "$ROOT"

echo "================================"
echo "       universeOS BUILDER"
echo "================================"

echo "[1/5] Checking build tools..."

for tool in make clang ld.lld xorriso; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "Missing dependency: $tool"
        exit 1
    }
done

echo "[2/5] Preparing build directory..."

mkdir -p build dist

echo "[3/5] Compiling kernel..."

make clean

make all TOOLCHAIN=llvm

echo "[4/5] Locating ISO..."

ISO="$(find . -maxdepth 1 -type f \
    -name '*.iso' -print -quit)"

if [[ -z "$ISO" ]]; then
    echo "ISO generation failed."
    exit 1
fi

cp "$ISO" dist/UniverseOS.iso

echo "[5/5] Generating release metadata..."

ruby tools/release/manifest.rb \
    dist/UniverseOS.iso

ruby tools/release/verify.rb

echo
echo "BUILD SUCCESSFUL"
echo "Artifact: dist/UniverseOS.iso"
