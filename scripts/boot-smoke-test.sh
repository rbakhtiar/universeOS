#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(pwd)"
cd "$ROOT"

ISO="build/universeOS.iso"
if [[ ! -s "$ISO" ]]; then
    echo "Missing bootable ISO: $ISO" >&2
    exit 1
fi

if ! command -v qemu-system-x86_64 >/dev/null 2>&1; then
    echo "Missing qemu-system-x86_64. Install qemu-system-x86." >&2
    exit 1
fi

LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

echo "Booting UniverseOS in QEMU (TCG, 512 MiB RAM)..."
set +e
timeout --signal=TERM --kill-after=3s 20s \
    qemu-system-x86_64 \
        -accel tcg \
        -machine pc \
        -m 512M \
        -vga std \
        -drive "file=$ISO,media=cdrom,readonly=on" \
        -boot order=d \
        -display none \
        -serial stdio \
        -monitor none \
        -no-reboot \
        -no-shutdown \
        >"$LOG" 2>&1
QEMU_STATUS=$?
set -e

# A successful kernel smoke test is expected to keep running until timeout.
if [[ "$QEMU_STATUS" -ne 124 && "$QEMU_STATUS" -ne 137 ]]; then
    echo "QEMU exited unexpectedly (status $QEMU_STATUS)." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] IDT installed" "$LOG"; then
    echo "UniverseOS did not install its exception IDT." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] physical memory manager online" "$LOG"; then
    echo "UniverseOS did not initialize its physical memory manager." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] kernel heap online" "$LOG"; then
    echo "UniverseOS kernel heap self-test did not pass." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] virtual memory manager online" "$LOG"; then
    echo "UniverseOS virtual memory manager self-test did not pass." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] device registry online" "$LOG"; then
    echo "UniverseOS device registry did not initialize." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Eq "\\[UniverseOS\\] PCI scan complete; devices=[1-9][0-9]*" "$LOG"; then
    echo "UniverseOS PCI enumeration did not discover any devices." >&2
    cat "$LOG" >&2
    exit 1
fi


if ! grep -Fq "[UniverseOS] cooperative scheduler online" "$LOG"; then
    echo "UniverseOS cooperative scheduler self-test did not pass." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] RAM filesystem online" "$LOG"; then
    echo "UniverseOS RAM filesystem self-test did not pass." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] shell ready" "$LOG"; then
    echo "UniverseOS command shell self-test did not pass." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] timer IRQ online; callback verified" "$LOG"; then
    echo "UniverseOS PIT timer IRQ did not fire." >&2
    cat "$LOG" >&2
    exit 1
fi

if grep -Fq "[UniverseOS] CPU EXCEPTION" "$LOG"; then
    echo "UniverseOS raised a CPU exception during startup." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] 100-module catalogue online" "$LOG"; then
    echo "UniverseOS 100-module catalogue was not loaded." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] block-device layer online" "$LOG"; then
    echo "UniverseOS block-device registry did not initialize." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] legacy ATA PIO devices=" "$LOG"; then
    echo "UniverseOS did not complete the legacy ATA probe." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Eq "\\[UniverseOS\\] (FAT32 volume mounted|no mountable FAT32 volume found)" "$LOG"; then
    echo "UniverseOS did not complete FAT32 volume discovery." >&2
    cat "$LOG" >&2
    exit 1
fi

if ! grep -Fq "[UniverseOS] module runtime online; ready=11/100" "$LOG"; then
    echo "UniverseOS module runtime did not initialize all bound modules." >&2
    cat "$LOG" >&2
    exit 1
fi

echo "UniverseOS QEMU boot smoke test: PASS"
