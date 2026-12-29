#!/usr/bin/env python3
"""Validate the 100-folder UniverseOS module catalogue before building."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_ROOT = ROOT / "kernel" / "modules"
EXPECTED_MODULES = 100
EXPECTED_GROUPS = 10
VALID_STATES = {
    "UNIVERSE_MODULE_ACTIVE": "ACTIVE",
    "UNIVERSE_MODULE_EXPERIMENTAL": "EXPERIMENTAL",
    "UNIVERSE_MODULE_PLANNED": "PLANNED",
}


def field(source: str, name: str) -> str | None:
    match = re.search(
        rf"\.{re.escape(name)}\s*=\s*\"([^\"\\]*(?:\\.[^\"\\]*)*)\"",
        source,
    )
    return match.group(1) if match else None


def fail(message: str) -> None:
    print(f"MODULE TREE ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> None:
    if not MODULE_ROOT.is_dir():
        fail("kernel/modules directory is missing")

    folders = sorted(path for path in MODULE_ROOT.glob("*/*") if path.is_dir())
    if len(folders) != EXPECTED_MODULES:
        fail(f"expected {EXPECTED_MODULES} module folders, found {len(folders)}")

    groups = {folder.parent.name for folder in folders}
    if len(groups) != EXPECTED_GROUPS:
        fail(f"expected {EXPECTED_GROUPS} subsystem groups, found {len(groups)}")

    seen_ids: set[str] = set()
    counts = {"ACTIVE": 0, "EXPERIMENTAL": 0, "PLANNED": 0}

    for folder in folders:
        source_path = folder / "module.c"
        readme_path = folder / "README.md"

        if not source_path.is_file():
            fail(f"{folder.relative_to(ROOT)} is missing module.c")
        if not readme_path.is_file():
            fail(f"{folder.relative_to(ROOT)} is missing README.md")

        source = source_path.read_text(encoding="utf-8")
        readme = readme_path.read_text(encoding="utf-8")

        module_id = field(source, "id")
        module_path = field(source, "module_path")
        implementation = field(source, "implementation_path")
        state_match = re.search(
            r"\.state\s*=\s*(UNIVERSE_MODULE_[A-Z_]+)", source
        )

        if not module_id or not module_path or implementation is None:
            fail(f"{source_path.relative_to(ROOT)} has an incomplete descriptor")
        if module_id in seen_ids:
            fail(f"duplicate module ID: {module_id}")
        seen_ids.add(module_id)

        expected_path = folder.relative_to(ROOT).as_posix()
        if module_path != expected_path:
            fail(f"{module_id} reports the wrong module_path: {module_path}")

        if not state_match or state_match.group(1) not in VALID_STATES:
            fail(f"{module_id} has an unknown implementation state")
        state = VALID_STATES[state_match.group(1)]

        readme_state = re.search(r"\*\*Status:\*\*\s*(ACTIVE|EXPERIMENTAL|PLANNED)", readme)
        if not readme_state or readme_state.group(1) != state:
            fail(f"{module_id} source state and README status disagree")

        if state == "PLANNED" and implementation:
            fail(f"planned module {module_id} claims an implementation path")
        if state != "PLANNED" and not implementation:
            fail(f"{state.lower()} module {module_id} has no implementation reference")

        if implementation:
            first_reference = implementation.split(";", 1)[0].strip()
            reference_path = ROOT / first_reference.rstrip("/")
            if not reference_path.exists():
                fail(f"{module_id} references missing source: {first_reference}")

        counts[state] += 1

    if len(seen_ids) != EXPECTED_MODULES:
        fail("not all module IDs are unique")

    print(
        "UniverseOS module tree: PASS "
        f"({EXPECTED_MODULES} folders, {EXPECTED_GROUPS} groups; "
        f"{counts['ACTIVE']} active, {counts['EXPERIMENTAL']} experimental, "
        f"{counts['PLANNED']} planned)"
    )


if __name__ == "__main__":
    main()
