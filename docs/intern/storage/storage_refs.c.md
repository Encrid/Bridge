# src/storage/storage_refs.c

This file makes and frees the index of references, counts its room at a barrier, and destroys the doomed holders.
`docs/decisions/entity_references.md` tells what a field of clear or cascade does.

## The make

With `[budget] references` at `BRIDGE_NONE`, nothing of the index exists, and each step of the index tests `refs` and returns.
Else the pool, both heads of each index, and the list of the doomed come at `storage_create`.

## Room

`storage_room_refs` runs after the room of the tables, in `reserve_all`.
For each changed entity that no other step dropped, it counts the fields of its set before and after the fold.
A destroyed entity counts 0 after. An entity that would need more fields than are free is dropped, with `SHORT_REFS`.
Each module with a change of it then fails at that barrier, as for `columns`: `docs/intern/storage/storage_settle.h.md`.

## The doom

`storage_doom` runs after the barrier, while some holder is doomed.
Each round folds the doomed as destroys, then reserves, tells the observers, marks the blocks of what goes, places, and settles the index.
A holder that a round destroys can doom its own holders, so the next round takes them. The chain ends, since each round destroys at least one entity.
As at any destroy, a kept component leaves a husk.

## Functions

| Function | Result |
| --- | --- |
| `storage_make_refs` | Makes the index, or nothing with no budget. False when the memory runs out. |
| `storage_drop_refs` | Frees the index, and the lists of fields of each type that is left: references and lists. |
| `storage_room_refs` | Drops each changed entity whose fields of clear and cascade do not fit. |
| `fold_doomed` | Folds each doomed holder as a destroy. A holder is doomed only while it lives. |
| `storage_doom` | Destroys the doomed holders, round by round, until none is left. |
