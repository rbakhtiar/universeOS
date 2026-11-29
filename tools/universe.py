#!/usr/bin/env python3

from pathlib import Path
from datetime import datetime
import argparse
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "universe.config.json"

PROJECT_FILES = [
    "kernel/kernel.cpp",
    "kernel/memory.c",
    "kernel/console.cpp",
    "kernel/interrupts.cpp",
    "kernel/panic.c",
    "system/runtime.cpp",
    "desktop/desktop.cpp",
    "shell/shell.cpp",
    "shell/universe.lisp",
    "tools/UniverseControl.cs",
    "tools/doctor.sh",
    "tools/metrics.R",
]

def banner():
    print("""
  _   _ _   _ ___ _____   _____ ____  ____
 | | | | \\ | |_ _|_   _| | ____/ ___||  _ \\
 | | | |  \\| || |  | |   |  _| \\___ \\| |_) |
 | |_| | |\\  || |  | |   | |___ ___) |  __/
  \\___/|_| \\_|___| |_|   |_____|____/|_|
             DEVELOPER TOOLKIT
""")

def status():
    print("PROJECT STATUS")
    print("------------------------------")

    existing = 0
    missing = 0

    for filename in PROJECT_FILES:
        path = ROOT / filename

        if path.exists():
            print(f"[OK]      {filename}")
            existing += 1
        else:
            print(f"[MISSING] {filename}")
            missing += 1

    print("------------------------------")
    print(f"Existing: {existing}")
    print(f"Missing:  {missing}")
    print(f"Completion: {existing / len(PROJECT_FILES) * 100:.1f}%")

def create_config():
    if CONFIG.exists():
        print("Configuration already exists.")
        return

    data = {
        "name": "universeOS",
        "version": "0.1.0",
        "architecture": "x86_64",
        "kernel": "hybrid",
        "bootloader": "Limine",
        "theme": "Emerald",
        "developer": "universeOS Project",
        "features": [
            "Kernel Memory Manager",
            "Serial Console",
            "Process Management",
            "Inter-process Communication",
            "Desktop Environment",
            "Command Interpreter"
        ]
    }

    CONFIG.write_text(json.dumps(data, indent=4) + "\n")
    print(f"Created {CONFIG.name}")

def show_config():
    if not CONFIG.exists():
        print("No configuration. Run: python3 tools/universe.py init")
        return

    data = json.loads(CONFIG.read_text())
    print(json.dumps(data, indent=4))

def git_info():
    try:
        result = subprocess.run(
            ["git", "status", "--short"],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=True
        )
        print("GIT WORKTREE")
        print("------------------------------")
        print(result.stdout or "Working tree clean.")
    except (FileNotFoundError, subprocess.CalledProcessError):
        print("Git is unavailable or this is not a repository.")

def generate_report():
    report = {
        "project": "universeOS",
        "generated": datetime.now().astimezone().isoformat(),
        "root": str(ROOT),
        "files": {}
    }

    for filename in PROJECT_FILES:
        path = ROOT / filename
        report["files"][filename] = {
            "exists": path.exists(),
            "bytes": path.stat().st_size if path.exists() else 0
        }

    output = ROOT / "universe-report.json"
    output.write_text(json.dumps(report, indent=4) + "\n")
    print(f"Report created: {output.name}")

def main():
    parser = argparse.ArgumentParser(
        description="universeOS developer toolkit"
    )

    parser.add_argument(
        "command",
        choices=["status", "init", "config", "git", "report"]
    )

    args = parser.parse_args()
    banner()

    if args.command == "status":
        status()
    elif args.command == "init":
        create_config()
    elif args.command == "config":
        show_config()
    elif args.command == "git":
        git_info()
    elif args.command == "report":
        generate_report()

if __name__ == "__main__":
    main()
