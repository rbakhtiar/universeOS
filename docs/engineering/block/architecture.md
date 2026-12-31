# BLOCK — architecture

> Planned subsystem engineering specification. Not implemented functionality evidence.

## Purpose
Set review criteria for the block subsystem's architecture and prevent assumptions from becoming undocumented kernel behavior.

## Design checklist
- Define responsibility, dependencies and public/private boundaries.
- Specify data layouts, ownership and object lifetime.
- Validate all untrusted data and reject overflow or out-of-range values.
- Document synchronization and interrupt-context restrictions.
- Define recovery, cleanup and bounded timeout behavior.
- Keep hardware backends replaceable for future ports.

## Verification checklist
Add automated tests for normal, invalid, boundary and resource-failure cases. Test integrated behavior under QEMU, preserve boot logs, and test physical hardware only on identified models. Report unsupported paths explicitly.

## Status
**Specification only. Implementation, integration and test results are required.**