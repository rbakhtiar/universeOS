# Virtual memory manager

UniverseOS currently uses four-level x86-64 page tables rooted at the active CR3
and accesses page-table pages through the Limine HHDM.

The 4 KiB mapping API validates canonical virtual addresses, alignment,
physical-address width, and caller-supplied leaf flags. The map operation creates
missing page-table levels and rolls back every intermediate table it created if
a later allocation or translation step fails. The caller retains ownership of
the mapped data frame.

The page-protection API changes permissions on an existing 4 KiB leaf without
changing its physical frame. It invalidates the matching TLB entry. Parent
entries may remain permissive because another leaf in the same subtree may
require broader permissions; access remains constrained by the leaf entry.

Unmapping removes the leaf and optionally returns its physical frame. It does
not free that data frame or reclaim empty page-table levels yet; ownership and
reclamation remain explicit responsibilities at this stage.

Host-side tests use a simulated CR3 value and a test HHDM backing region. They
cover mapping, offset translation, duplicate mappings, permission changes,
unmapping, malformed inputs, and allocation-exhaustion rollback. The CR3 test
hook is compiled only with UNIVERSE_VMM_TEST and is absent from kernel builds.
