# Virtual memory manager

UniverseOS currently uses four-level x86-64 page tables rooted at the active CR3
and accesses page-table pages through the Limine HHDM.

The 4 KiB mapping API validates canonical virtual addresses, alignment,
physical-address width, and caller-supplied leaf flags. The map operation creates
missing page-table levels and rolls back every intermediate table it created if
a later allocation or translation step fails. The caller retains ownership of
the mapped data frame.

The page-protection API changes permissions on an existing 4 KiB leaf without
changing its physical frame. It invalidates the matching TLB entry. When a
mapping is promoted to user-accessible, the manager also sets the required U/S
bits in every ancestor entry; the leaf still controls access to that mapping.

Unmapping removes the leaf and optionally returns its physical frame. The
manager invalidates the TLB entry and reclaims empty page-table levels from the
bottom up. It returns those table frames to the physical allocator when they
are allocator-owned. It never frees the mapped data frame; ownership remains
with the caller.

Host-side tests use a simulated CR3 value and a test HHDM backing region. They
cover mapping, offset translation, duplicate mappings, permission changes,
unmapping, malformed inputs, and allocation-exhaustion rollback. The CR3 test
hook is compiled only with UNIVERSE_VMM_TEST and is absent from kernel builds.


## User address-space foundations

The VMM creates registered private four-level page-table roots. A new root
copies the kernel's upper 256 PML4 entries, while its lower 256 entries remain
private and empty. User mappings reject the null page and kernel-half addresses.
The API supports per-space mapping, translation, unmapping, activation, and
teardown. Teardown releases page-table frames but leaves mapped data frames
owned by the caller.

This is address-space infrastructure only. Ring-3 entry, per-process stacks,
system-call entry, executable loading, and scheduler integration are separate
features and are not enabled by this API alone.

User-space page mappings also expose a per-space protection operation. Global
TLB mappings are rejected for user pages so that user translations cannot
survive an address-space switch as global entries.


## x86-64 no-execute and W^X

VMM initialization checks the extended CPUID NX feature and enables EFER.NXE
when supported. Mapping/protection accepts the no-execute page bit only when
the CPU has enabled it. User address-space operations reject writable pages
that are not marked no-execute, preventing writable-and-executable user
mappings through these APIs. CPUs without NX can still boot, but the VMM
reports the feature unavailable and rejects NX mappings.

The W^X restriction applies to generic VMM mapping/protection as well as
address-space-specific APIs: any user+writable mapping must also be no-execute.
