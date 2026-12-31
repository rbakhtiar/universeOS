#!/usr/bin/env bash

set -u

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PASS=0
WARN=0
FAIL=0

green() { printf '\033[32m%s\033[0m\n' "$1"; }
yellow() { printf '\033[33m%s\033[0m\n' "$1"; }
red() { printf '\033[31m%s\033[0m\n' "$1"; }

check_file() {
    local file="$1"

    if [[ -f "$PROJECT_ROOT/$file" ]]; then
        green "[PASS] $file"
        ((PASS+=1))
    else
        red "[FAIL] $file is missing"
        ((FAIL+=1))
    fi
}

check_command() {
    local command_name="$1"

    if command -v "$command_name" >/dev/null 2>&1; then
        green "[PASS] $command_name available"
        ((PASS+=1))
    else
        yellow "[WARN] $command_name unavailable"
        ((WARN+=1))
    fi
}

echo "=================================="
echo "       UNIVERSEOS SYSTEM DOCTOR"
echo "=================================="
echo "Project: $PROJECT_ROOT"
echo

echo "[1] Checking project files"

check_file "kernel/kernel.cpp"
check_file "kernel/memory.c"
check_file "kernel/console.cpp"
check_file "kernel/interrupts.cpp"
check_file "kernel/panic.c"
check_file "system/runtime.cpp"
check_file "tools/UniverseControls.cs"
check_file "tools/universe.py"
check_file "shell/universe.lisp"
check_file "tools/metrics.R"

echo
echo "[2] Checking development tools"

check_command "git"
check_command "make"
check_command "clang++"
check_command "python3"
check_command "ruby"
check_command "Rscript"

echo
echo "[3] Checking repository state"

if command -v git >/dev/null 2>&1 &&
   git -C "$PROJECT_ROOT" rev-parse --is-inside-work-tree \
   >/dev/null 2>&1; then
    green "[PASS] Git repository detected"
    ((PASS+=1))

    echo "Branch: $(git -C "$PROJECT_ROOT" branch --show-current)"
    echo "Latest commit: $(git -C "$PROJECT_ROOT" log -1 --format='%h %s' 2>/dev/null || echo unavailable)"
else
    yellow "[WARN] Git repository not detected"
    ((WARN+=1))
fi

echo
echo "=================================="
echo "PASS: $PASS | WARN: $WARN | FAIL: $FAIL"
echo "=================================="

if (( FAIL > 0 )); then
    exit 1
fi

exit 0
