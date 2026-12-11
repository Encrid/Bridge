# src/abi/abi_group.c

This file checks the groups of `BRIDGE_OR` of a system or an observer: `docs/extern/bridge_abi.h.md`, *Groups*.
A group is a run of terms of `BRIDGE_OR`. `abi_check_term` checks each member alone, and `abi_subscribe` checks the groups once all terms are read.

## Functions

| Function | Result |
| --- | --- |
| `get_oper` | The operator of term `i`, or `BRIDGE_AND` past the last term, which ends a group. |
| `abi_check_member` | Refuses a member that is kept in no table: a sparse set, a singleton or direct-indexed. 1 with a refusal. |
| `abi_check_groups` | Refuses the first group of one term. 1 with a refusal. |
