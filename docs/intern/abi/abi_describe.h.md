# src/abi/abi_describe.h

This header gives what the files of `describe` share: the call in progress, the list of the world and the writer of a description.

## Types

### describing_t

A call of `describe` in progress.

| Field | Content |
| --- | --- |
| `m` | The module that calls. |
| `l` | The copy of the `bridge_lookup_t` that the module stated. |
| `c` | The type that the lookup found. |
| `constants` | Where the rows of the constants go: an offset into the private memory, at a multiple of 8. |
| `text` | Where the next text goes: an offset into the private memory. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `abi_find_listed` | `src/abi/abi_listed.c` | Finds a type of the list by its name: `docs/intern/abi/abi_listed.c.md`, *Functions*. |
| `abi_write_description` | `src/abi/abi_description.c` | Writes the description of the type into the room: `docs/intern/abi/abi_description.c.md`, *Functions*. |
