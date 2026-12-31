# BOOT — architecture

> Engineering specification for UniverseOS. This document describes design and validation work; it does not claim implementation or device qualification.

## Objective
Define the boot subsystem's architecture requirements in a way that can be implemented incrementally, tested independently and integrated without destabilizing the existing x86-64 boot path.

## Requirements
- Keep architecture-independent policy separate from x86-64 hardware mechanisms.
- Validate all externally supplied lengths, addresses, identifiers and state transitions.
- Make ownership, lifetime, concurrency and failure behavior explicit.
- Use fixed-width types for hardware-facing structures and documented ABI boundaries.
- Keep initialization order and dependencies visible; avoid hidden global side effects.
- Report errors through bounded serial diagnostics without trusting malformed input.

## Safety rules
Reject malformed input before mutating state. Handle resource exhaustion explicitly. Bound hardware waits. Unwind partially acquired resources. Never treat a QEMU pass as proof of physical-device support.

## Verification
Add host-side unit tests for pure logic, kernel integration tests for state transitions, QEMU smoke tests for the supported virtual profile, and separate physical-device tests for each named target. Record commit SHA, toolchain, machine profile, command, result and serial log.

## Current status
**Specification only — implementation and test evidence are required.** Existing UniverseOS is an early-stage x86-64 prototype with a Limine boot path, freestanding C++20 kernel, framebuffer demo, PS/2 polling and physical page-frame allocator.