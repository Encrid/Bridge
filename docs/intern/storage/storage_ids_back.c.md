# src/storage/storage_ids_back.c

This file gives back the ids of a module that failed to load or to reload, so that the free ids are as they were.

## Why the free ids go back as they were

The image holds the free ids, their order and their generations, and `bridge_checksum` hashes the image.
A failed load that destroyed its ids would raise their generations and change their order.
Then two peers, one of which tried that load, would have two checksums, and their next spawns would give two ids.
`storage_release` destroys ids in that way, so it serves an id of a module that ran.

This file serves a load that fails, and a reload that fails while its old instance still runs.
No change is applied between the start of such a module and its failure.
So no entity table holds one of its ids, and no reference names one.
After a `shutdown`, a reference can name one: `docs/intern/reload/reload_fail.c.md`.

No reader of the shared index ever saw one, since only a barrier hands an id out.
So Bridge can write each entry back as it was, and no observer hears of it.
The take of the ids stamped their pages at the tick of now, so to give them back stamps nothing.

## The order

Storage took the ids one after the other, so they go back from the last one to the first one.
The workers of a module take their ids after the module, so they give theirs back first, the last worker first.
A group reload takes its members out in the same order: the last one that started goes first.

`storage_mark_ids` notes two values before the ids are taken: the first index never used, and `low` of the range of the module.
An index at or after the noted one was never used, so it leaves the index again.
The order makes it the last index in use at that time, so `high` goes down to it.
Each other index goes back to the head of the free list, or to its range, at the generation that its id holds.

A module that takes over the ids of an old instance has no mark, and its count is 0. Those ids stay with the old record.

## Functions

| Function | Result |
| --- | --- |
| `give_index` | Makes one index free again, as it was before `storage_reserve` took it. |
| `give_block` | Gives the ids of one module or worker back, and puts `low` of its range back if the module has a mark. |
| `storage_mark_ids` | Notes in `id_mark` where storage takes the next ids from. |
| `storage_give_ids` | Gives the ids of the workers and of the module back. |
