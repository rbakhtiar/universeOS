# System Calls

## Current status
UniverseOS does not yet provide a documented, stable user-mode system-call ABI. User-mode transitions and process isolation remain future work.

## Design requirements
A future ABI should document syscall numbers and arguments, register preservation, return values, x86-64 entry/return mechanisms, user-pointer validation, error codes, versioning, permission checks, and isolation boundaries.

A syscall implementation must be tested from user mode. Kernel-internal function calls do not demonstrate a user/kernel syscall boundary.
