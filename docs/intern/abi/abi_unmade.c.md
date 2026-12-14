# src/abi/abi_unmade.c

This file refuses a type that `abi_make_type` could not make: `docs/intern/abi/abi_make.c.md`.
It frees what was had of the type first.

Storage refuses a type for want of room in `[budget] columns`. The type asked for the value of a singleton, the cells of a direct-indexed type, or those of its lists.
A singleton or a direct-indexed type takes its own cells first, then those of its lists. So its reason names both, when it holds lists.

## Functions

| Function | Result |
| --- | --- |
| `say_unfit` | Refuses the type for want of room in `[budget] columns`, with the size that the type asked for. Gives 1. |
| `abi_say_unmade` | Frees the copied descriptor, the references and the lists of a type that is not made, and the type. Then it refuses the type: for want of memory, or of room. Gives 1. |
