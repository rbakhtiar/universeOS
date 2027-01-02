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
| Files and Notepad | RAM-backed prototype | Data does not survive reboot |
| Packaged wallpapers | Boot-time Limine modules; P3 decoding | Files packaged in ISO, not arbitrary disk browsing |
| Persistent block storage | Not implemented | No working block-device driver |
| PCI enumeration | Implemented | PCI configuration mechanism #1 discovery; host-side classification tests |
| VirtIO block discovery | Implemented | QEMU CI observes the discovery serial marker; discovery is not block I/O |
| VirtIO block driver | Planned | BAR setup, capabilities, queues, DMA and requests remain unimplemented |
| GPT partition parsing | Planned | Must include CRC, bounds, and overflow validation |
| Persistent filesystem and VFS | Planned | Filesystem format not yet implemented |
| USB controller detection | Planned | No USB host-controller driver |
| USB HID keyboard/mouse | Planned | Existing input is basic PS/2 polling |
| USB mass storage | Planned, later stage | Depends on reliable USB host-controller and bulk-transfer support |
| Clock and Settings | Basic runtime controls implemented | Preferences reset on reboot; no persistent settings store |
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

## Latest CI evidence

The GitHub Actions workflow run **#393** on 2027-01-02 completed successfully for commit `85c0695a9bb61f04f250323d0b90f584be8a33fb`. The workflow builds and verifies the kernel/ISO, runs its configured host-side tests, and performs QEMU boot smoke tests. See the [workflow run](https://github.com/rbakhtiar/universeOS/actions/runs/53257737902).

A passing workflow verifies only the checks that workflow actually performs. It does not qualify physical hardware, validate interactive desktop behaviour, or establish production readiness.

## PCI and VirtIO discovery

The kernel contains PCI configuration-mechanism-1 enumeration and reports recognized transitional (0x1001) or modern (0x1042) VirtIO block PCI functions during boot. Host-side classification tests are available through `make pci-test`.

This is not a working VirtIO block driver. BAR mapping, PCI command-register setup, VirtIO capability parsing, feature negotiation, DMA queue setup, request completion, and QEMU disk read/write verification remain unimplemented. The CI workflow attaches a disposable 16 MiB VirtIO block disk and requires the kernel's discovery serial marker; this demonstrates device discovery only, not disk access.

## Updating this page

When changing a status, link the relevant implementation and test. Record the tested commit, QEMU version/configuration, and limitations. A design document or roadmap checkbox alone does not make a feature implemented.
