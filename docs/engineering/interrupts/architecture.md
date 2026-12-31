# INTERRUPTS — architecture

> UniverseOS engineering specification; not an implementation claim.

## Objective
Specify the interrupts subsystem's architecture requirements for incremental integration into the existing x86-64 kernel.

## Requirements
- Separate generic policy from architecture-specific mechanisms.
- Validate all untrusted sizes, addresses, identifiers and state transitions.
- Define ownership, lifetime, concurrency and error behavior.
- Use fixed-width types at hardware and ABI boundaries.
- Keep initialization dependencies explicit and observable.
- Bound waits and diagnostics; fail safely on malformed input and resource exhaustion.

## Verification
Use host unit tests for pure logic, kernel integration tests for state transitions, QEMU tests for the supported virtual machine, and separate physical-device qualification for each named target. Record commit, toolchain, platform, command, result and serial log.

## Status
**Specification only.** UniverseOS remains an early-stage x86-64 prototype; implementation and evidence are required before claiming support.