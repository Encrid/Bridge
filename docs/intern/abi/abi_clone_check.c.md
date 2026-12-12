# src/abi/abi_clone_check.c

This file checks a `bridge_clone_t` before `clone` queues it: `docs/extern/bridge_abi.h.md`, *clone*.

## The checks

- The count is 1 at least.
- The sources and the room for new ids each start at a multiple of 8, and lie inside the scratch arena.
- No source is the id 0.
- The module can write each type that a source carries, but for types of `BRIDGE_ON_DESTROY_KEEP` or `BRIDGE_ON_CLONE_SKIP`, which are not copied. A singleton is on no entity, so `storage_has_type` passes over it. It walks the listed types, which leave out each superseded one.
- The block holds an id for each source. Else the reason says why, as for `spawn`.

The grants are read from what each source carries at the call. A dead source carries nothing, so it passes.

## Functions

| Function | Result |
| --- | --- |
| `check_room` | Checks the bound and the place of a list of `count` ids. 1 with a refusal. |
| `check_grants` | Checks that the module can write each copied type that the source carries. 1 with a refusal. |
| `check_sources` | Refuses a source of id 0, and checks the grants of each source. 1 with a refusal. |
| `abi_check_clone` | Each check, in order. 1 with a refusal. |
