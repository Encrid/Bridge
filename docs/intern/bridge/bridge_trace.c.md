# src/bridge/bridge_trace.c

This file gives `bridge_set_trace`: `docs/extern/bridge.h.md`, *bridge_set_trace*.

## The setting

The function and its `ud` live in the world, and each worker reads them while a phase runs.
So the call claims the world as `bridge_set_order` does, and only the owner of the claim sets them.
A null function also forgets `ud`, so no stale pointer of the host stays.

## Functions

| Function | Result |
| --- | --- |
| `bridge_set_trace` | Sets or clears the trace of the world. 1 when the world is null or the caller does not own its claim. |
