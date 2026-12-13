# src/abi/abi_slice.c

This file guards the two entries that change the state of a whole module: `alloc` and `find`.

## The guard

The slices of a split system run at once, on the instance of the module and on its workers: `docs/decisions/split_systems.md`.
`alloc` takes bytes from the share of the module, and `find` can add a type to the module.
If two slices made such a call, the result would depend on which thread came first.
So a call from a system that has slices is refused, and the system fails with the reason.
A system with no slices calls the entry as before.

## Functions

| Function | Result |
| --- | --- |
| `refuse_slice` | Refuses the call of an entry from a slice. 1 with a refusal. |
| `abi_alloc_whole` | `alloc` for a system with no slices. A slice is refused. |
| `abi_find_whole` | `find` for a system with no slices. A slice is refused. |
