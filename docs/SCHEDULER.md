# Scheduler

## Current status
A complete preemptive process scheduler and task-switching system are not currently documented as implemented. The prototype should not be described as supporting general multitasking processes.

## Future design and validation
A scheduler should define task/thread structures, saved CPU context, context-switch rules, scheduling policy, interrupt-safe queues, stack lifecycle, synchronization, and SMP behaviour. Tests should cover switching, starvation, priorities, and timer-driven preemption.

Integration requires a working timer interrupt path and a clearly defined interrupt/context-switch contract.
