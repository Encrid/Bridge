# src/abi/abi_struct.c

This file finds the struct that an entry gets at `at`, after it checks the size that the struct states.
`docs/extern/bridge_abi.h.md`, *The size of a struct*, tells what a module writes.

## The check

`declare`, `add_system`, `observe`, `describe` and `find` call `abi_get_stated` before they copy their struct.
It reads `struct_size` alone first, so a struct of another layout is never read past its first field.
Then it refuses each size but the one that this Bridge reads, with both sizes in the reason.
Last, it checks that the whole struct lies in the scratch arena: a struct can begin in it and end past it.

The reason of a refusal names the entry, so each entry keeps its own words: `docs/extern/bridge_abi.h.md`, *Messages*.

## Functions

| Function | Result |
| --- | --- |
| `abi_get_stated` | Where the struct is in the private memory, or `nullptr` after a refusal. |
