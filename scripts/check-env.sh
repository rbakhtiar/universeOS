#!/usr/bin/env bash
set -euo pipefail

echo "UNIVERSEOS DEVELOPMENT ENVIRONMENT"
echo "=================================="

REQUIRED=(
    git
    make
    gcc
    g++
    nasm
    rustc
    rustup
    xorriso
    curl
    ruby
    python3
)

MISSING=0
for tool in "${REQUIRED[@]}"; do
    if command -v "$tool" >/dev/null 2>&1; then
        printf '[OK]      %s\n' "$tool"
    else
        printf '[MISSING] %s\n' "$tool"
        MISSING=1
    fi
done

if [[ "$MISSING" -ne 0 ]]; then
    echo
    echo "Install the missing build dependencies and run this check again."
    exit 1
fi

if rustup target list --installed | grep -qx 'x86_64-unknown-none'; then
    echo "[OK]      rust target x86_64-unknown-none"
else
    echo "[MISSING] rust target x86_64-unknown-none"
    echo "          Install it with: rustup target add x86_64-unknown-none"
    MISSING=1
fi

if [[ "$MISSING" -ne 0 ]]; then
    exit 1
fi

echo
echo "Build environment check successful."
