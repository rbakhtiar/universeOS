# Development Status

This page separates implementation from verification. Source code, design documents, emulator tests, and physical-device qualification are different evidence levels.

## Status definitions

- **Implemented:** code exists in the current repository.
- **Verified in CI/QEMU:** automated tests exercise the feature in the recorded virtual-machine configuration.
- **Partially implemented:** supporting code exists, but the complete feature is not operational.
- **Planned:** future work; not implemented yet.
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
| Window management improvements | Planned | Existing movable windows; advanced focus/resize behaviour needs work |
| Files and Notepad | RAM-backed prototype | Data does not survive reboot |
| Persistent block storage | Not implemented | No block-device driver |
| VirtIO block driver | Planned | First storage driver target for QEMU |
| GPT partition parsing | Planned | Must include CRC, bounds, and overflow validation |
| Persistent filesystem and VFS | Planned | Filesystem format not yet implemented |
| USB controller detection | Planned | No USB host-controller driver |
| USB HID keyboard/mouse | Planned | Existing input is basic PS/2 polling |
| USB mass storage | Planned, later stage | Depends on reliable USB host-controller and bulk-transfer support |
| Clock and Settings improvements | Planned | Clock and settings need further validation and persistence design |
| APIC interrupt routing/timer | Partially implemented | MADT discovery/MMIO setup; I/O APIC inputs masked, legacy PIC/PIT active |
| Scheduler and task switching | Planned | No complete general-purpose scheduler |
| User mode and system calls | Planned | No user-mode transition or stable syscall ABI |
| SMP and synchronization | Planned | No SMP-safe locking or remote TLB shootdowns |
| Full ACPI power management | Planned | Not implemented |
| Physical laptop qualification | Not qualified | Requires testing on each exact target model |

## Verification levels

1. **Build checked:** compiler and linker completed successfully.
2. **Artifact checked:** ELF and ISO structure checks passed.
3. **Automated self-test:** a kernel self-test ran and reported success.
4. **Emulator tested:** behaviour was observed in a named QEMU configuration.
5. **Physical-device tested:** behaviour was tested on the exact device and firmware configuration recorded.

A QEMU boot is not proof of physical-device compatibility, security, or production readiness.

## Updating this page

When changing a status, link the relevant implementation and test. Record the tested commit, QEMU version/configuration, and limitations. A design document or roadmap checkbox alone does not make a feature implemented.


## PCI and VirtIO discovery update

The kernel now contains a PCI configuration-mechanism-1 enumeration stage and reports recognized transitional (0x1001) or modern (0x1042) VirtIO block PCI functions during boot. Host-side classification tests are available through `make pci-test`.

This is not a working VirtIO block driver. BAR mapping, PCI command-register setup, VirtIO capability parsing, feature negotiation, DMA queue setup, request completion, and QEMU disk read/write verification remain unimplemented.

The GitHub Actions workflow now compiles/runs the PCI classification and block-API host tests, attaches a disposable 16 MiB VirtIO block disk to each QEMU smoke-test run, and requires the kernel's VirtIO block discovery serial marker. This configuration has been committed but its workflow result has not yet been observed.
