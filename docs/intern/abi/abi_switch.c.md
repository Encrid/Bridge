# src/abi/abi_switch.c

This file carries the switch of a system through a reload: `docs/decisions/system_switch.md`.

## The match

Each system of a reloaded module is a new one, and so its flag `off` starts at 0.
`reloads` of the new module is the old module while its `init` or `reload` registers.
The new system looks among the old systems of its kind, systems or observers, for its own name.
If it finds one, it takes its `off`. Else it starts on.
A load has no old module, so each system starts on.

The old systems are still there, parked, while the new module registers: `docs/intern/abi/abi_alloc.c.md`, *A parked system*.

## Functions

| Function | Result |
| --- | --- |
| `abi_was_off` | Whether the old system that has its name and its kind was off. False with no old module, or no such name. |
