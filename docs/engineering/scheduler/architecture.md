# SCHEDULER — architecture

> UniverseOS engineering plan; specifications do not imply implementation.

## Purpose
Set the architecture contract for scheduler, including its responsibilities, dependencies, failure handling and acceptance evidence.

## Design constraints
- Preserve a small, reviewable boundary between generic kernel policy and x86-64 mechanisms.
- Validate all lengths, offsets, addresses and identifiers before use.
- Define object ownership, lifetime, locking and re-entrancy rules.
- Make initialization and teardown repeatable and safe after partial failure.
- Use bounded waits, explicit errors and useful serial diagnostics.
- Keep the kernel freestanding and avoid accidental hosted-library dependencies.

## Acceptance tests
Cover normal operation, malformed input, boundary conditions, overflow, resource exhaustion, timeouts and cleanup. Require host unit tests where possible, integration tests, a QEMU boot check and separate device qualification. Record toolchain and hardware details with every result.

## Status
**Specification only; code, integration and test evidence are still required.**