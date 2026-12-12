# src/abi/abi_idle.c

This file checks the `idle` and the `run` fields of a system statement: `docs/extern/bridge_abi.h.md`, *add_system*.

## The check

An observer states no `idle`, so the check passes it.
A system states `BRIDGE_IDLE_RUN` or `BRIDGE_IDLE_SKIP`. Zero and each other value are refused.
A skip needs a term of `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR`, since only such a term selects the rows that a skip waits for.
The terms are not checked yet, so the check reads only their `oper`, from where `read_stated` found them.

An observer states no `run` either. A system states `BRIDGE_RUN_SHARED` or `BRIDGE_RUN_EXCLUSIVE`, and each other value is refused.

## Functions

| Function | Result |
| --- | --- |
| `abi_check_idle` | Refuses an `idle` that is no item, and a skip with no term of `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR`. 1 with a refusal. |
| `abi_check_run` | Refuses a `run` that is no item. 1 with a refusal. |
