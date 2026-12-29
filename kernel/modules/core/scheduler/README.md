# Cooperative task scheduler

- **Module ID:** `core.scheduler`
- **Subsystem:** Kernel Core
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/core/scheduler`
- **Current implementation reference:** `kernel/task.c; kernel/arch.asm`

UniverseOS currently supports up to eight single-core cooperative kernel tasks.
Each task receives a private 16 KiB stack and is selected through explicit
context-switch/yield calls. When a task returns, it is marked finished. Its
stack slot is reclaimed only after execution has returned to the kernel stack,
so the scheduler never frees a stack that is still in use. Reclaimed slots can
be reused by later tasks, while task identifiers continue increasing.

Host-side tests cover bounded capacity, rejection of invalid task entries,
finished-task reaping, and slot reuse. The host test substitutes a context
switch stub; the real assembly context-switch path is exercised by the QEMU
boot smoke test.

This remains a cooperative scheduler: tasks must yield voluntarily. It does
not yet provide timer-driven preemption, SMP scheduling, user-mode processes,
or per-process address spaces.

## Next engineering milestone

Add timer-driven preemption only after the interrupt frame, kernel stack
switching, scheduler invariants, and interrupt-safe synchronization are
designed and tested together.
