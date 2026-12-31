# ACPI — architecture

> UniverseOS engineering specification; implementation status must be established separately.

## Scope
Capture the acpi subsystem's architecture requirements, expected failure behavior and test evidence.

## Rules
1. Keep interfaces narrow, typed and documented.
2. Validate device/firmware input before parsing or acting on it.
3. Guard integer arithmetic, memory ranges and buffer lengths.
4. Define who owns each resource and when it may be released.
5. Document concurrency, re-entrancy and interrupt-context constraints.
6. Ensure partial initialization can unwind safely.
7. Make errors observable and bounded.

## Test plan
Include unit, integration and emulator tests, plus model-specific physical validation where applicable. Cover malformed input, edge cases, exhaustion, timeouts and cleanup. Attach reproducible logs and toolchain versions to results.

## Status
**Design specification only; no production or compatibility claim.**