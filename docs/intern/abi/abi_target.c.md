# src/abi/abi_target.c

This file checks the target terms of a system: `docs/extern/bridge_abi.h.md`, *Target terms*.

## The checks

A target term reads a reference of the last plain term ahead of it. `abi_check_targets` runs once all the terms are read.
It keeps in `follows` of the term the index of the term it follows, for the list that storage writes. That index has 32 bits, as the count of the terms.

Each of these refuses the system, naming the term:

- No earlier term is a term that a target term can follow.
- The term it follows is not of `BRIDGE_AND`.
- `field` is past the references of that type. A type that only keeps has none to follow.
- The system has a term of `BRIDGE_CHANGED`, which the changes of a target would not reach.

## Functions

| Function | Result |
| --- | --- |
| `is_target` | Whether term `i` is of `BRIDGE_TARGET_AND` or `BRIDGE_TARGET_NOT`. |
| `check_holder` | Refuses target term `i` when term `h`, which it follows, is not of `BRIDGE_AND`, or has no reference `field`. |
| `check_one` | Finds the term that target term `i` follows, and keeps it in `follows`. Refuses the term when there is none. |
| `abi_check_targets` | Checks each target term of a system, and refuses a system that has one with a term of `BRIDGE_CHANGED`. 1 with a refusal. |
