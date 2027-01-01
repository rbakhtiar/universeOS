# Security Model and Known Limitations

## Scope

UniverseOS is an early-stage x86-64 operating-system prototype. This page records current security-related mechanisms and gaps; it is not a security certification or claim that the kernel is hardened for untrusted workloads.

## Existing foundations

- The kernel is built freestanding, without C++ exceptions or RTTI.
- CPU feature discovery checks whether selected processor features are available.
- NX is enabled only when the CPU and required MSR support are detected; heap pages are non-executable when NX is available.
- The kernel has a basic IDT with fatal diagnostic exception stubs.
- Release tooling verifies SHA-256 manifests and rejects malformed digests and unsafe artifact names.

These mechanisms have limited scope. For example, a release checksum detects a mismatch against a known digest; it does not authenticate who produced the artifact unless the digest itself is obtained through a trusted channel.

## Important limitations

- There is no user-mode process/address-space isolation yet.
- There are no complete system-call privilege boundaries.
- The VMM and heap require serialized access; SMP locks and remote TLB shootdowns are not implemented.
- Exception stubs are diagnostic and do not provide comprehensive recovery.
- Persistent storage and a complete driver model are not implemented.
- Physical-device security behaviour has not been qualified.

## Security goals for future work

1. Define the threat model and trusted computing base.
2. Implement and test privilege transitions and isolated process address spaces.
3. Add robust validation at system-call, filesystem, and driver boundaries.
4. Add synchronization and memory-safety tests for concurrent kernel activity.
5. Design secure boot/update and recovery flows appropriate to the target hardware.
6. Establish vulnerability triage, reproducible builds, and release-signing procedures.
7. Review third-party code, dependencies, and license obligations.

## Reporting

Follow the repository's [Security Policy](../SECURITY.md). Do not use experimental builds on devices containing important data or for safety-critical tasks.
