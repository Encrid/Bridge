# src/block/block_budget.c

This file checks the budget of a deployment, key by key.
Each amount must be set, and each count that may be none must be a count or none.

## The budget of a deployment

The budget has two tiers, because two things are sized.
The deployment states the shared tier in `bridge_budget_t`, and the library reads it when it creates the world: `docs/extern/bridge.h.md`, *bridge_budget_t*.
One shared block serves each module, so no single module can size it.
The budget comes as a struct, because the library reads no file.
Each module states its own tier when it loads: `docs/intern/module/module_check_fit.c.md`, *The budget of a module*.

`tables` counts what exists at one time, and not what ever existed.
A table lives while it has rows, so the number to state is how many sets of components the entities carry at one time.
`tables` sizes what storage keeps for each table, and the `column_base` of each module.
In `columns`, the block of a table also holds the ids of its entities: `docs/intern/storage/storage_layout.h.md`, *The layout of a block*.

`types` and `systems` count what exists at one time, across every module.
With these two keys, everything that storage holds is known and allocated when the world is made, and storage allocates nothing after.
A `declare` or an `add_system` past its key is refused, by name, and the first call of that module fails.

`terms` is a key because storage keeps the terms of a system in a record made with the world, so the record has a length.
No module compiles against the number.

`sparse_sets` and `direct_indexed` are keys because of what those two storage layouts keep for each entity there may be.
A sparse set keeps an index for each entity, and a direct-indexed component keeps a bit for each entity.
How many such components there will be is not known when the world is made, so the deployment states it.
Either may be none, which is `BRIDGE_NONE`. Zero is unset, and the check refuses it.

`references` is a key because the index of references has an entry for each field of clear or cascade: `docs/decisions/entity_references.md`.
It may be none too, and then `declare` refuses such a field.

`heap` is a key because the lists and strings that outgrow their rows live there: `docs/intern/region/heap.h.md`.
`messages` is a key because the batch of one call of the host lives there: `docs/intern/storage/storage_message.c.md`.
It may be none, and then `declare` refuses each type that holds lists or strings.

`modules` bounds how many records of modules exist at one time.
A load takes a record and an unload frees it, and a load with no record left is refused.

Each amount of the budget is fixed for as long as the block exists.
A block handed to a backend cannot move, so no budget grows.

## No defaults

A default is a value that nobody accounted for, so the library takes none.
A key left unset in every source is an error, which names the key at create.
A host may let a deployment state one value for many modules: that value is still stated.
No key of this budget has a floor.
A floor that clamps a value would change what the deployment stated, with nobody told.

## The checks

1. Refuse the first of the eight amounts left at 0: `entities`, `persistent`, `columns`, `modules`, `tables`, `types`, `systems`, `terms`.
2. Refuse `sparse_sets`, `direct_indexed`, `references`, `heap` or `messages` that is neither `BRIDGE_NONE` nor a count from 1 to `UINT32_MAX`.
3. Refuse the counts that storage or its hash of tables cannot hold: `docs/intern/block/block_counts.c.md`, *The checks*.

The first fault ends the check, with one record that names the key.
The bounds of the offsets are in one place: `docs/intern/block/block_layout.c.md`, *The limits*.

## Functions

| Function | Result |
| --- | --- |
| `is_unset` | Refuses an amount left at 0, by its key. 1 with a record. |
| `is_miscounted` | Refuses a count that may be none and is neither a count nor `BRIDGE_NONE`. Zero is unset. 1 with a record. |
| `has_unset` | Refuses a budget that leaves one of its eight amounts unset, at the first. 1 with a record. |
| `is_short_heap` | Refuses a `heap` below 16 bytes, which holds no block. 1 with a record. |
| `block_check_budget` | Refuses a budget with a key unset, a count that is neither a count nor none, a short heap, or a count that `block_check_counts` refuses. 1 with a record. |
