# VMM — architecture

> UniverseOS design and validation contract. This file is a specification, not proof of a working feature.

## Scope
Define the vmm subsystem's architecture expectations, its boundaries with neighboring kernel components, and the evidence required before integration.

## Engineering rules
- Keep hardware-specific code behind a narrow interface.
- Check bounds, alignment, arithmetic overflow and object lifetime at subsystem boundaries.
- Document ownership, locking, interrupt-context restrictions and initialization order.
- Return explicit status codes; never hide partial failure.
- Do not allocate or block in interrupt context unless the implementation explicitly guarantees safety.
- Keep diagnostics bounded and avoid trusting firmware or device-provided data.

## Verification plan
Test valid and malformed inputs, boundary values, resource exhaustion, cleanup after partial failure and repeated initialization/teardown. Run host tests, kernel integration tests and QEMU smoke tests. Qualify physical hardware independently and identify exact model/firmware revisions.

## Status
**Design specification — implementation, review and passing tests remain necessary.**