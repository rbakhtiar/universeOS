# Application Development

## Current application model

UniverseOS does not yet support ordinary user-mode applications. The current Files, Terminal, Clock, Notepad and Settings applications are built into the kernel's framebuffer desktop code. They execute in the kernel environment and share its address space and privileges.

There is no stable system-call ABI, process loader, user-mode runtime, application package format, or third-party application SDK. Consequently, an application written for Linux, Windows, or another operating system cannot currently be expected to run on UniverseOS.

## Before changing an application

1. Read the current desktop implementation in `kernel/kernel.cpp` and the internal interfaces documented in [API_REFERENCE.md](API_REFERENCE.md).
2. Inspect the current drawing, input, window and application-dispatch code before adding a new path. Reuse existing helpers rather than inventing an undocumented public API.
3. Keep application state bounded and handle input carefully; this code runs in the kernel.
4. Do not assume persistent storage. Files and Notepad currently use RAM-backed/demo data. Wallpaper modules are packaged into the boot ISO and supplied at boot by Limine.
5. Avoid blocking or unbounded work in the main kernel loop. Do not introduce interrupt-unsafe operations into interrupt context.
6. Document new controls, keyboard behaviour, limitations and any configuration/build steps in [desktop-apps.md](desktop-apps.md).

## Build and test

Follow the root [README](../README.md) and [BUILDING.md](BUILDING.md) to build the kernel and ISO. Run the automated checks described in [TESTING.md](TESTING.md), then boot the ISO in QEMU and manually exercise the affected app.

The existing CI/QEMU smoke test checks kernel boot and selected self-test markers. It does not prove that every desktop interaction, mouse gesture, application workflow or physical device works. Record manual test steps and observed results.

## Design requirements for new desktop features

- Keep input handling explicit and validate bounds before changing state.
- Keep drawing within framebuffer dimensions and use the existing framebuffer helpers.
- Ensure closing, opening, dragging and switching windows do not leave stale pixels or corrupt other application state.
- Make failure and unsupported states visible instead of silently claiming success.
- Keep runtime-only settings clearly labelled as non-persistent.
- Update documentation in the same change as the implementation.

## Future user-mode application support

A proper application platform will require, at minimum, a defined executable format and loader, privilege separation, per-process virtual address spaces, a stable system-call ABI, process lifecycle and scheduling, an application-facing graphics/input interface, and a security model. These are future kernel milestones, not facilities available today.
