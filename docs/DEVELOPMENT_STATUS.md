# Development Status

This page separates implementation from verification. A feature being present in source code does not automatically mean it is fully tested or production-ready.

## Status definitions

- **Implemented:** code exists in the current repository.
- **Verified in CI/QEMU:** the automated workflow exercises the feature in its current virtual-machine test.
- **Partially implemented:** some supporting code exists, but the complete feature is not operational.
- **Planned:** work is listed for the future; it is not implemented yet.
- **Not qualified:** no compatibility claim has been established for physical hardware.

## Current snapshot

| Area | Implementation status | Verification / boundary |
| --- | --- | --- |
| x86-64 boot | Implemented | ISO build checks and QEMU q35 boot smoke test |
| CPU discovery | Implemented | Boot diagnostics and CI marker |
| IDT exceptions | Basic diagnostic stubs implemented | Not a complete recoverable exception system |
| Physical page allocator | Implemented | Boot-time self-test in QEMU |
| Virtual memory | Basic four-level page-table manager implemented | Boot-time self-test; no SMP-safe TLB shootdowns |
| Kernel heap | 16 MiB page-backed allocator implemented | Boot-time self-test; page granularity only |
| Framebuffer desktop | Implemented | Manual visual testing; not fully covered by CI |
| PS/2 input | Basic polling implemented | Interactive behaviour needs manual testing |
| APIC | MADT discovery and MMIO setup partially implemented | I/O APIC inputs remain masked; legacy PIC/PIT is active |
| Persistent storage | Not implemented | Files and Notepad data are RAM-backed |
| User-mode processes and isolation | Planned | No user-mode address-space transition |
| USB and networking | Planned | No complete device/network stack |
| Full ACPI power management | Planned | Not implemented |
| Physical laptop qualification | Not qualified | Requires testing on each exact target model |

## Verification levels

Use these labels in release notes and issue reports:

1. **Build checked:** compiler and linker completed successfully.
2. **Artifact checked:** ELF and ISO structure checks passed.
3. **Automated self-test:** a kernel self-test ran and reported success.
4. **Emulator tested:** behaviour was observed in a named QEMU configuration.
5. **Physical-device tested:** behaviour was tested on the exact device and firmware configuration recorded.

A QEMU boot is not proof of physical-device compatibility, security, or production readiness.

## Updating this page

When changing a status, link the relevant implementation and test. Record the tested commit, QEMU version/configuration, and any limitations. Do not mark a planned feature implemented merely because design documentation exists.
