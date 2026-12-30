#!/usr/bin/env bash

set -Eeuo pipefail

echo "UNIVERSEOS DEVELOPMENT ENVIRONMENT"
echo "=================================="

REQUIRED=(
    git
    make
    gcc
    g++
    nasm
    rustc
    xorriso
    curl
    ruby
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
    echo "Build environment is incomplete."
    exit 1
fi

TARGET_LIBDIR="$(rustc --print target-libdir --target x86_64-unknown-none 2>/dev/null)" || {
    echo "Missing Rust target: x86_64-unknown-none"
    echo "Run: rustup target add x86_64-unknown-none"
    exit 1
}

if [[ ! -d "$TARGET_LIBDIR" ]]; then
    echo "Missing Rust target libraries: x86_64-unknown-none"
    echo "Run: rustup target add x86_64-unknown-none"
    exit 1
fi

echo
echo "Build environment is ready."
