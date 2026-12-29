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
