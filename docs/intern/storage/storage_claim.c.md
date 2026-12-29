# src/storage/storage_claim.c

This file places the host's entities at chosen ids of a range: `docs/extern/bridge.h.md`, *bridge_spawn_at*.

## A claim, then a place

`storage_claim` clears the free bit of the index, so a second claim of the same index in one list fails.
The caller claims each id of the list first, and gives each claim back when one fails. So a list applies whole, or not at all.
`storage_place` then writes the generation of the id, and shows the entity in the shared index, empty, as a hand-out does.

## Functions

| Function | Result |
| --- | --- |
| `storage_claim` | Claims the index of an id, and gives 0. It gives 1 for an index in no range, 2 for a bad generation, and 3 for an index that is not free. |
| `storage_unclaim` | Gives a claimed index back to its range. |
| `storage_place` | Makes the id an empty entity that exists, in both indices. |

`storage_place` stamps the page of the index: `docs/intern/storage/storage_page.h.md`.
`storage_claim` and `storage_unclaim` stamp nothing. In the same call, the host places each claimed id, or gives it back.
| `storage_id_of` | The id of an index, at its current generation. |
