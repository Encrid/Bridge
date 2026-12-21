# src/schedule/schedule_trace.c

This file calls the function of the host at one step of a run or of a barrier: `docs/extern/bridge.h.md`, *bridge_set_trace*.

## The call

`run_system` tests the pointer of the world, and calls here only while a host listens. So a world with no trace pays one test for each run.
The step carries the full name of the system, kept with its length since the registration, so no call counts bytes.
`block_barrier_once` tests the same pointer before it calls here for a barrier.
A barrier carries the fixed name `barrier` and the flag `barrier`, which no system has: `docs/decisions/barrier_trace.md`.

## Functions

| Function | Result |
| --- | --- |
| `schedule_trace` | Calls the trace of the world with the full name of a system, the step, and whether it is an observer. |
| `schedule_trace_barrier` | Calls the trace of the world with the name `barrier`, the step, and the flag `barrier` at 1. |
