# src/storage/storage_check_world.c

This file checks a world after an apply wrote it, before the world runs: `docs/intern/storage/storage_restore.c.md`.

## The checks

The places in the columns, in the heap and in the arena must not overlap, and must end below `used`.
The places must also hold each byte below `used`. Else the budget would lose bytes that no owner has.
The sum of the shares that `bridge_module_usage` tells would then differ from `bridge_usage`: `docs/extern/bridge.h.md`, *bridge_module_usage_row_t*.
This is the last check, since each other one gives a reason that tells more.

The read of the shares already checks that they count `arena_ranges` ranges: `docs/intern/storage/storage_restore_space.c.md`.
Then the index, the tables, the sparse sets and the references must agree.
Then the cells of the lists must name their blocks: `docs/intern/storage/storage_check_lists.c.md`.
Last, the spawn blocks and the clones must hold only the ids of their modules: `docs/intern/storage/storage_check_queue.c.md`.

## The facts that an image states

A module of another machine can make an image, or a delta with a true checksum. So storage compares each fact with the count that it makes itself.
A delta joins to a whole image first, so the same checks read it.

| Fact | Check |
| --- | --- |
| The kinds, the ids and the sizes of the types, the modules, the systems | The same as in this world, in `docs/intern/storage/storage_restore_manifest.c.md`. |
| `high`, the free list, the place and the generation of each entity, `low` of each id range | Each entry is walked: `docs/intern/storage/storage_check_index.c.md`. |
| The husks | Only a live entity is one: the same file. What it carries: `docs/intern/storage/storage_check_husks.c.md`. |
| The free tables, the kept tables, the names, the matches of the systems | Each list is walked: `docs/intern/storage/storage_check_tables.c.md`. |
| The rows and the set of a table | `docs/intern/storage/storage_restore_tables.c.md` and `docs/intern/storage/storage_restore_set.c.md`. |
| The rows of a sparse set, the bits of a direct-indexed type | Each names a live entity: `docs/intern/storage/storage_check_sets.c.md`. |
| `ref_used`, the entries and the lists of the references | Counted from the entities, and each entry against its field: `docs/intern/storage/storage_check_refs.c.md`. |
| The cells of the lists, the blocks of the heap, the count of dying blocks | One block for each cell, one cell for each block: `docs/intern/storage/storage_check_lists.c.md`. |
| The gaps and `used` of the columns, the heap and the arena, the ranges of the shares | No overlap, all below `used`, and no byte without a holder: this file. |
| The spawn blocks, the changes and the marks of the queues, the messages | `docs/intern/storage/storage_check_queue.c.md` and `docs/intern/storage/storage_restore_change.c.md`. |

A wrong value of these facts does no harm to the memory, so nothing counts them:

- The stamps, the ticks, `emptied`, `turns` and the counts of failures. They only move the time of a filter, of a free or of a stop.
- `lead_rows` of a system. The publish of the apply sets it again if the system chooses a lead or lists ids. So with other terms the world can have another checksum than the image: `docs/extern/bridge.h.md`, *Other terms*.
- `working` of a module. The first barrier after the apply finds the modules that have work: `docs/intern/block/block_apply.c.md`, *The first apply after an image*.
- A live table with no type, or one with no name while no other table has its set. An entity that joins finds or makes another table, and the empty one goes free.
- The `row` of a free id of an id range. A spawn writes it new.

## Functions

| Function | Result |
| --- | --- |
| `check_heap` | Gives how many bytes of the heap no gap and no block holds, or `SPACE_OVERLAPS`. |
| `check_arena` | Gives the same for the gaps and the shares of the arena. |
| `count_room` | Gives the count of places that the checks need. |
| `storage_keep_peaks` | Copies out each peak of use, or puts each one back. A copy also keeps the most entities and tables in the storage. |
| `storage_check_world` | Runs all checks of the world. |
