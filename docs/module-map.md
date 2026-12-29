# UniverseOS module map

Exactly 100 module folders are tracked under `kernel/modules/`, in 10 subsystem groups. Status describes implementation maturity, not a promise of hardware compatibility.

| # | Group | Module ID | Status | Purpose |
|---:|---|---|---|---|
| 1 | Kernel Core | `core.boot` | **ACTIVE** | Limine requests, entry assembly, early kernel initialization. |
| 2 | Kernel Core | `core.cpu` | **EXPERIMENTAL** | CPUID feature discovery and processor identity reporting. |
| 3 | Kernel Core | `core.panic` | **EXPERIMENTAL** | Fatal error reporting, assertion failures, and safe CPU halt. |
| 4 | Kernel Core | `core.serial` | **ACTIVE** | COM1 initialization and serial output for boot diagnostics. |
| 5 | Kernel Core | `core.interrupts` | **ACTIVE** | IDT gates, CPU exception dispatch, registered IRQ callbacks, controlled PIC masking, and PIT timer IRQ. |
| 6 | Kernel Core | `core.scheduler` | **ACTIVE** | Single-core cooperative kernel tasks with private stacks and context switching. |
| 7 | Kernel Core | `core.syscalls` | **PLANNED** | Future user-to-kernel call boundary with validated arguments and return codes. |
| 8 | Kernel Core | `core.smp` | **PLANNED** | AP startup, per-CPU state, synchronization, and cross-CPU scheduling. |
| 9 | Kernel Core | `core.module_registry` | **ACTIVE** | Compile-time catalogue of subsystem descriptors and implementation status. |
| 10 | Kernel Core | `core.clock` | **ACTIVE** | PIT tick source and timer-device reporting; high-resolution clocks remain future work. |
| 11 | Memory Management | `memory.physical` | **ACTIVE** | Bounded 4 KiB frame allocator populated from Limine usable regions. |
| 12 | Memory Management | `memory.virtual` | **ACTIVE** | Four-level x86-64 page-table map, unmap, and translation helpers. |
| 13 | Memory Management | `memory.heap` | **ACTIVE** | Page-backed slab heap for small kernel allocations. |
| 14 | Memory Management | `memory.address_space` | **PLANNED** | Per-process page-table roots, user mappings, and address-space switching. |
| 15 | Memory Management | `memory.slab` | **ACTIVE** | Small-object size classes used by the current early kernel heap. |
| 16 | Memory Management | `memory.cache` | **PLANNED** | Reusable typed caches for frequently allocated kernel objects. |
| 17 | Memory Management | `memory.dma` | **PLANNED** | Device-visible buffers, alignment constraints, and physical-address limits. |
| 18 | Memory Management | `memory.swap` | **PLANNED** | Future backing-store policy for evicted anonymous memory pages. |
| 19 | Memory Management | `memory.protection` | **PLANNED** | W^X policy, guard pages, kernel/user access policy, and page permissions. |
| 20 | Memory Management | `memory.page_zero` | **ACTIVE** | Physical page allocation through the HHDM with deterministic zero-fill. |
| 21 | Storage Devices | `storage.ramfs` | **ACTIVE** | Volatile filesystem with directories and page-backed files. |
| 22 | Storage Devices | `storage.block` | **EXPERIMENTAL** | Module-managed sector I/O registry with read-only/flush policies; physical drivers are not yet connected. |
| 23 | Storage Devices | `storage.partition` | **EXPERIMENTAL** | Read-only GPT header/table validation and bounded partition metadata; not yet boot-integrated. |
| 24 | Storage Devices | `storage.ata` | **PLANNED** | Legacy ATA PIO probing and block I/O. |
| 25 | Storage Devices | `storage.ahci` | **PLANNED** | SATA host-controller discovery, command lists, and DMA. |
| 26 | Storage Devices | `storage.nvme` | **PLANNED** | PCI NVMe queue setup, namespaces, and asynchronous I/O. |
| 27 | Storage Devices | `storage.ramdisk` | **EXPERIMENTAL** | Tested memory-backed block driver; backing memory supplied by caller and not persistent. |
| 28 | Storage Devices | `storage.page_cache` | **PLANNED** | Caching of file-backed pages and writeback policies. |
| 29 | Storage Devices | `storage.flush` | **PLANNED** | Durability ordering and device flush semantics. |
| 30 | Storage Devices | `storage.health` | **PLANNED** | Device error counters, timeouts, and health reporting. |
| 31 | Hardware Drivers | `drivers.ps2` | **ACTIVE** | Polling controller driver with bounded waits and mouse initialization. |
| 32 | Hardware Drivers | `drivers.keyboard` | **EXPERIMENTAL** | Current scan-code translation and keyboard state handling. |
| 33 | Hardware Drivers | `drivers.mouse` | **EXPERIMENTAL** | Current three-byte PS/2 packet decoding and pointer state. |
| 34 | Hardware Drivers | `drivers.framebuffer` | **ACTIVE** | Limine framebuffer validation and direct pixel rendering. |
| 35 | Hardware Drivers | `drivers.pit` | **ACTIVE** | PIT channel 0 configured for a 100 Hz IRQ tick. |
| 36 | Hardware Drivers | `drivers.pci` | **EXPERIMENTAL** | PCI configuration-space discovery and device identification (enumeration only). |
| 37 | Hardware Drivers | `drivers.usb_core` | **PLANNED** | Host-controller abstraction and USB device enumeration. |
| 38 | Hardware Drivers | `drivers.usb_hid` | **PLANNED** | Keyboard and mouse reports over USB HID. |
| 39 | Hardware Drivers | `drivers.acpi` | **PLANNED** | RSDP/RSDT/XSDT discovery and hardware description parsing. |
| 40 | Hardware Drivers | `drivers.audio` | **PLANNED** | PCM output abstraction and hardware-specific audio drivers. |
| 41 | Filesystem Services | `filesystem.path` | **ACTIVE** | Absolute-path traversal and rejection of dot/dot-dot components. |
| 42 | Filesystem Services | `filesystem.directory` | **ACTIVE** | Creation and lookup of in-memory directory nodes. |
| 43 | Filesystem Services | `filesystem.file_io` | **ACTIVE** | Offset-based file reads and writes spanning physical pages. |
| 44 | Filesystem Services | `filesystem.mount` | **PLANNED** | Filesystem mount points and namespace attachment. |
| 45 | Filesystem Services | `filesystem.initramfs` | **PLANNED** | Boot-time archive parsing and initial userland files. |
| 46 | Filesystem Services | `filesystem.devfs` | **PLANNED** | Device-node view of the kernel device registry. |
| 47 | Filesystem Services | `filesystem.procfs` | **PLANNED** | Introspection view for tasks, memory, and kernel statistics. |
| 48 | Filesystem Services | `filesystem.fat` | **PLANNED** | FAT volume parsing and persistent file access. |
| 49 | Filesystem Services | `filesystem.ext2` | **PLANNED** | Read/write support for a simple journaling-free disk filesystem. |
| 50 | Filesystem Services | `filesystem.permissions` | **PLANNED** | Ownership, mode bits, access checks, and metadata validation. |
| 51 | Networking | `network.ethernet` | **PLANNED** | Network interface frame send/receive abstraction. |
| 52 | Networking | `network.arp` | **PLANNED** | IPv4-to-MAC address resolution and neighbour cache. |
| 53 | Networking | `network.ipv4` | **PLANNED** | IPv4 packet parsing, routing, and fragmentation policy. |
| 54 | Networking | `network.ipv6` | **PLANNED** | IPv6 addressing, extension-header parsing, and neighbour discovery. |
| 55 | Networking | `network.icmp` | **PLANNED** | Ping, error reporting, and path MTU support. |
| 56 | Networking | `network.dhcp` | **PLANNED** | Dynamic IPv4 address and network configuration. |
| 57 | Networking | `network.dns` | **PLANNED** | Name resolution with bounded parsing and caching. |
| 58 | Networking | `network.udp` | **PLANNED** | Datagram socket transport and checksum validation. |
| 59 | Networking | `network.tcp` | **PLANNED** | Reliable streams, congestion control, and retransmission timers. |
| 60 | Networking | `network.sockets` | **PLANNED** | User-facing network endpoint API and buffer ownership. |
| 61 | Security | `security.boot_verify` | **PLANNED** | Boot-chain verification and trusted image policy. |
| 62 | Security | `security.identity` | **PLANNED** | UID/GID model and identity lookup. |
| 63 | Security | `security.capability` | **PLANNED** | Fine-grained kernel object access rights. |
| 64 | Security | `security.keyring` | **PLANNED** | Kernel key storage and key lifecycle interfaces. |
| 65 | Security | `security.crypto` | **PLANNED** | Audited cryptographic primitives and constant-time helpers. |
| 66 | Security | `security.random` | **PLANNED** | Hardware/software entropy collection and CSPRNG. |
| 67 | Security | `security.audit` | **PLANNED** | Structured record of privileged and security-sensitive operations. |
| 68 | Security | `security.aslr` | **PLANNED** | Randomized user address-space layout. |
| 69 | Security | `security.syscall_guard` | **PLANNED** | Pointer, range, permission, and operation validation at syscall boundaries. |
| 70 | Security | `security.isolation` | **PLANNED** | User/kernel separation and protected process address spaces. |
| 71 | User Space | `userland.init` | **PLANNED** | First user-space process and service launch policy. |
| 72 | User Space | `userland.shell` | **EXPERIMENTAL** | Built-in kernel-mode command shell using the RAM filesystem; not yet isolated in ring 3. |
| 73 | User Space | `userland.libc` | **PLANNED** | User-space ABI wrappers, memory routines, and formatted I/O. |
| 74 | User Space | `userland.runtime` | **EXPERIMENTAL** | Existing process/message prototype; not yet a user-mode execution environment. |
| 75 | User Space | `userland.packages` | **EXPERIMENTAL** | Package install/update/remove workflows and dependency checks. |
| 76 | User Space | `userland.package_index` | **EXPERIMENTAL** | Existing package catalogue and index tooling. |
| 77 | User Space | `userland.services` | **PLANNED** | System service lifecycle and dependency ordering. |
| 78 | User Space | `userland.login` | **PLANNED** | Authentication UI and session startup. |
| 79 | User Space | `userland.settings` | **EXPERIMENTAL** | Existing settings utility prototype for configuration management. |
| 80 | User Space | `userland.diagnostics` | **EXPERIMENTAL** | Existing environment-check script and diagnostics tooling. |
| 81 | Graphics and Desktop | `graphics.framebuffer` | **ACTIVE** | Pixel output, clipping, and framebuffer-backed graphics. |
| 82 | Graphics and Desktop | `graphics.primitives` | **ACTIVE** | Rectangle, outline, glyph, and text rendering helpers. |
| 83 | Graphics and Desktop | `graphics.font` | **ACTIVE** | Embedded bitmap glyphs and scaled text rendering. |
| 84 | Graphics and Desktop | `graphics.cursor` | **ACTIVE** | Software pointer state and cursor drawing. |
| 85 | Graphics and Desktop | `graphics.window_manager` | **EXPERIMENTAL** | Existing desktop window state and layout prototype. |
| 86 | Graphics and Desktop | `graphics.compositor` | **PLANNED** | Layer composition, damage regions, and frame scheduling. |
| 87 | Graphics and Desktop | `graphics.input_events` | **EXPERIMENTAL** | Keyboard and mouse events delivered to desktop interaction logic. |
| 88 | Graphics and Desktop | `graphics.themes` | **EXPERIMENTAL** | Colour palette, style tokens, and desktop theme configuration. |
| 89 | Graphics and Desktop | `graphics.display_modes` | **PLANNED** | Resolution enumeration, mode selection, and display validation. |
| 90 | Graphics and Desktop | `graphics.screenshots` | **PLANNED** | Framebuffer capture and image encoding. |
| 91 | Developer Tooling | `tooling.build` | **ACTIVE** | Make-based freestanding build, ISO generation, and dependency checks. |
| 92 | Developer Tooling | `tooling.ci` | **ACTIVE** | GitHub Actions build, host tests, release verification, and artifact upload. |
| 93 | Developer Tooling | `tooling.emulator` | **ACTIVE** | QEMU boot test checking kernel initialization and runtime self-tests. |
| 94 | Developer Tooling | `tooling.release` | **ACTIVE** | SHA-256 release manifest generation and verification. |
| 95 | Developer Tooling | `tooling.package_catalog` | **EXPERIMENTAL** | Existing package listing and index utilities. |
| 96 | Developer Tooling | `tooling.metrics` | **EXPERIMENTAL** | Existing metrics prototype; not integrated into kernel runtime. |
| 97 | Developer Tooling | `tooling.documentation` | **ACTIVE** | Build, architecture, limitation, and subsystem documentation. |
| 98 | Developer Tooling | `tooling.debugger` | **PLANNED** | Breakpoint, symbol, and register inspection support. |
| 99 | Developer Tooling | `tooling.tracing` | **PLANNED** | Tracepoints, ring buffers, and event correlation. |
| 100 | Developer Tooling | `tooling.image_builder` | **EXPERIMENTAL** | Existing build helper prototype for system image preparation. |

## Status definitions

- **ACTIVE:** included in the active kernel build and exercised by current host or QEMU validation for the described scope.
- **EXPERIMENTAL:** a partial prototype exists, but it is not a complete production feature and may not run in the booted kernel.
- **PLANNED:** design catalogue only; the feature is not implemented.

All 100 folders contain a `module.c` descriptor and a local `README.md`. These descriptors are metadata; they do not dynamically load drivers or activate planned features.

## Runtime execution status

The module catalogue is a static build-time index, not a dynamic binary loader.
The static runtime currently binds ten implemented kernel services to lifecycle
hooks and boot-time self-tests: `core.boot`, `core.module_registry`,
`core.interrupts`, `core.clock`, `core.scheduler`, `memory.physical`,
`memory.virtual`, `memory.heap`, `storage.ramfs`, and `drivers.ps2`.
Other folders remain experimental or planned according to their descriptor
status; a folder existing does not mean the feature is finished.

The built-in shell's `modules` command summarizes catalogue labels; `module-status` summarizes the separate runtime states (bound, ready, and failed) for modules with linked operations.
