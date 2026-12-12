# The empty tables

The question: when does storage free a table that has no row?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A table of storage holds the entities of one archetype. Storage frees a table at the end of the barrier that left it with no row.
An archetype that empties and fills again, such as one of short-lived entities, then costs a new table at each fill.
A new table takes an id, a place in the hash, a block, and a match against the terms of each system and observer.

The spans of each system that reads it change twice: once when the table goes, and once when it comes back.
Any project on Bridge with entities that come and go meets this, at each barrier where it happens.
A solution keeps an empty table for a time that the deployment states, and frees it after.

## 1. The problem

- `forget_all` gives back each touched table that has no row when the barrier ends.
- `make_table` makes the table again at the next barrier that puts a row in that archetype.
- `list_table` then tests the set of the table against the record of terms of each system and observer.
- A table that a system reads changes the list of that system, so storage writes its spans again.
- No setting tells how long an empty table stays. A deployment cannot trade the memory of an empty table against the time to make it again.

## 2. What is written

```text
docs/intern/storage/storage_forget.h.md, *Functions*
  "Forgets the fold, and gives back each touched table that has no row."
docs/extern/bridge.h.md, *The tables of storage*
  "table_growth, table_hash_fill and table_retry tune the tables of storage: the memory that they take against the time that they take."
docs/contributing/needs.md, *Control*
  "A feature that costs memory or time is a setting."
```

## 3. References

Each reference was read on 2026-12-10, in the research reports of `D:/Work/m42/research`.

| Reference | What it does with an empty table |
| --- | --- |
| flecs, `ecs_delete_empty_tables`: https://github.com/SanderMertens/flecs/blob/master/include/flecs.h, lines 2432 to 2484 | Keeps it. A call counts a generation for each empty table. At `clear_generation` it frees the arrays of the table; at `delete_generation` it deletes the table. A table that fills again starts its count again. |
| Bevy, https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/archetype.rs, lines 14 to 15 | Never frees an archetype or a table: they stay until the world goes. `World::clear_entities` empties them and keeps them. |
| Unity Entities, `EntityComponentStore.cs` of the package `com.unity.entities`, lines 2424 to 2445 | Frees an empty chunk, and pools up to 16 empty chunks for any archetype. The archetype stays. |

What the references teach:

- No reference frees the archetype at once. Two keep it for good, and flecs frees it only after a count of generations.
- flecs splits the memory of the rows from the table itself: the arrays go first, the table later.
- Unity bounds the memory that it keeps with a count, and keeps the archetype, which costs little.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: free at the barrier that emptied it | The least memory. | A table that empties and fills again costs a new table, a match against each query, and new spans, each time. | The least memory, and a new table and its matches each time a table fills again. |
| B. Never free, as Bevy | No cost to fill again. | The ids and the matches of each archetype ever made stay. A world that makes many archetypes runs out of table ids. | No cost to fill again, and a world that can run out of table ids. |
| C. Keep for a count of barriers that a setting states, as flecs | The deployment chooses. A table that flickers stays. | A list of the empty tables, in order of age. | A table that flickers stays with its columns, for a count of barriers. |
| D. C, and the empty table gives its block of columns back at once | The kept table costs no column memory, so it never makes a grow fail. | A table that fills again takes a block again. | A table that flickers stays with no column memory, and takes a block again when it fills. |
| E. A pool of empty blocks, as Unity | Blocks come back fast. | Bridge has no fixed block size: a block fits its table. | Blocks that come back fast, for a storage of one block size, which Bridge is not. |

## 5. Overlap

- `free_table` already does each step of a free, and `make_table` already finds a table by its set.
- The touched tables already reach `forget_all`, so it meets each table that emptied in the barrier.
- `block_column_free` already gives a block back, as `close_table` does.

Thus option D adds a list and a count, and no new mechanism.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | No: a match against each query at each fill | Yes | Yes | Yes: a block to take, and no match | Yes |
| Scalable | Partly: the cost grows with the count of queries | No: ids run out | Yes: bounded by the setting and the room | Yes | Partly |
| Future-proof | Yes | No | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | Yes | Yes: no column memory kept | No: a pool to size |
| Explicit | Partly: no setting | No | Yes | Yes | Partly |
| Portable | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes: the order of age is the order of the barriers | Yes |
| Control | No | No | Yes | Yes | Partly |

## 7. Tailor

Option D is the base. Each choice below names the need that it serves.

| Choice | Need |
| --- | --- |
| A deployment setting `table_keep`: the count of barriers that an empty table waits, the barrier that emptied it included. Zero is unset. | Control, Explicit |
| At 1, storage frees a table at the barrier that emptied it, as now. | Explicit |
| An empty table gives back its block of columns. Its id, its set, its hash entry and its matches stay. | Minimal, Fast |
| Storage keeps the empty tables in a list, in the order that they emptied. Each barrier frees from the head while the oldest reached its age. | Scalable, Deterministic |
| A table leaves the list as soon as a change picks it, before any row goes in. | Explicit |
| When a new archetype finds no table id, storage frees the oldest empty table first. So an empty table that waits fails no change that 1 would let through. | Control |
| An unload and a reload free each empty table, since they remove types that a table can hold. | Explicit |
| A kept table stays in the spans, with 0 rows. Its spans then do not change while it is empty. | Fast |
| Each type that a kept table carries has `BRIDGE_CARRIED` in `column_base`, not 0. 0 says that the table lacks the type, and a group of `BRIDGE_OR` reads it so. | Explicit |

The setting is a `uint32_t` of `bridge_config_t`, in room that was padding, so the struct kept its size. The static checks of `include/bridge.h` state its offset.
`BRIDGE_HOST_ABI` stays 1, since the host seam is not complete.

The host memory: 12 bytes for each table id, for the list and the age.

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never alone: `table_keep` at 1 gives it. |
| B | A deployment that needs no table freed sets `table_keep` to its most. |
| C | A measure where the take of a block again costs more than the column memory that a kept block holds. |
| E | Blocks of one fixed size in storage. |

What step 3 lists and the table above leaves open:

- flecs keeps its empty tables apart from the walk of a query: Out. A kept table stays in the spans with 0 rows, so they do not change while it is empty: Fast. It comes back if walks of kept tables cost more, in a measure, than a write of the spans at each empty and fill.
- A kept table holds no column, so its base cannot be a column. Two other bases were weighed, each Out:
  - 0, as the first build gave. It says that the table lacks the type, which is false: Explicit. It never comes back, since a group of `BRIDGE_OR` reads 0 as a lack.
  - A shared column of no rows, with its bits and its count before it. It costs a block of the shared memory: Minimal. It comes back if a backend must read the count of a toggle with no test of the base.
- Bevy and Unity match a new table through an index of the components: Out. Storage tests a new table against each query once, when it makes the table. A kept table makes that rarer. It comes back if that match shows in a profile, at a barrier that makes many tables.
