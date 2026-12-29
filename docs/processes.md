# Process management foundation

UniverseOS now has a bounded process table with monotonically assigned nonzero
PIDs, parent/child relationships, process names, per-process VMM roots, and
READY/RUNNING/ZOMBIE lifecycle states. A process may be activated (switching
CR3 to its isolated user address space), exited, and reaped by its parent.
Waiting is currently non-blocking: it returns while the child remains alive,
then reclaims the child's address-space page tables after exit.

This is process bookkeeping and address-space switching infrastructure, not
a complete userspace runtime. It does not yet create a ring-3 CPU context,
save/restore user register frames, schedule processes, load ELF executables,
or provide a system-call ABI. The address-space layer leaves mapped data-frame
ownership with the caller, so future executable and anonymous-memory loaders
must track and release their frames before process reaping.


## Process-owned user pages

Processes can allocate zeroed physical pages and map them into their own user
address spaces. The manager tracks every page allocated through this API,
supports explicit unmap/free, and releases remaining tracked frames when a
zombie is reaped. Children of an exiting process are reparented to the kernel
so they remain waitable. Direct VMM mappings made outside the process API stay
caller-owned and are not silently freed by the process manager.


## Static ELF64 image loading

The process manager can load little-endian x86-64 ELF64 `ET_EXEC` images with
bounded `PT_LOAD` segments. It validates header/table bounds, segment
file/memory sizes, user-address limits, page alignment, non-overlapping page
ranges, and the executable entry point. It rejects dynamic interpreters,
dynamic linking, TLS, and writable-plus-executable segments.

Loaded pages receive user permissions; writable data and the four-page user
stack are marked no-execute, while executable segments are read-only. BSS is
zero-filled by the page allocator. The entry point and initial user stack
pointer are recorded in process metadata.

This prepares an image but does not enter ring 3. The GDT/TSS privilege
transition, process register context, syscall ABI, and user-mode scheduler
remain separate work.
