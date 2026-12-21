# The column hashes

The question: when does storage take the memory of the column hashes of `validate`?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*. Built in v0.12.0. Recorded on 2026-12-21.

## 0. Where it sits

`validate` hashes each column after each system, and warns on a column that changed with no term of `BRIDGE_WRITE`.
It keeps the last hash of each column in `col_hash`, one `uint64_t` for each pair of a table id and a type.
Before v0.12.0, storage took `col_hash` at `bridge_create` also with `validate` off, and never read it.

Any world of Bridge meets this, since each world has tables and types.
A solution takes `col_hash` only when `validate` is on. A world with `validate` off then keeps that memory.

## 1. The problem

- `col_hash` has the shape of `columns`: the room of tables times the room of types.
- A world of 4096 tables and 256 types takes 8 MiB of hashes that it never reads.
- The size grows with the budget of tables and of types, not with a use of `validate`.
- A shipped game runs with `validate` off, so it pays the most for nothing.

## 2. What is written

```text
docs/extern/bridge.h.md, *validate*
  "With validate on, Bridge hashes each column after each system runs, and compares it to the hash before."
docs/intern/storage/storage_validate.c.md, *The baseline*
  "col_hash holds the last hash of each column, beside columns and with the same shape."
docs/contributing/needs.md, *The needs*
  "Fast: ... A round makes no copy, takes no lock and makes no allocation that its work does not need."
```

## 3. References

Row S1 and the row named Validate mode, in the research reports of `D:/Work/m42/research`, give these references. They were read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Unity Entities, archetypes: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/concepts-archetypes.html | An archetype is one set of components. Its entities live in chunks of 16 KiB, with one array for each component and one of entities. A remove moves the last entity into the hole. A chunk is made when the others are full, and freed when empty. |
| flecs, `ecs_table_t`: https://github.com/SanderMertens/flecs/blob/master/src/storage/table.h | A table has an array of entities and one column for each component with data. A tag has no column. A graph links the tables by the edges of an add or a remove. |
| Bevy, `Table` and `Archetype`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/storage/table/mod.rs | A table has one column for each of its components, and a list of entities. An archetype points to one table. Archetypes that differ only by sparse-set components share a table. An `Edges` cache on each archetype keeps the moves for each bundle. A component is in a table by default. |
| EnTT, the sparse sets: https://github.com/skypjack/entt/blob/master/docs/md/entity.md | No archetype: a sparse set for each type. A full-owning group keeps its pools in one order. |
| Unreal Mass, `FMassEntityManager`: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassEntity/FMassEntityManager | An archetype is one set of fragments and tags, and of groups. It holds its entities in chunks of a fixed size. The manager finds an archetype by a hash of its fragments, and keeps a map from each fragment type to its archetypes. |
| Bridge before v0.12.0, `validate` | Hashes each column after each system, and warns on a write with no write term. Runs the systems one at a time. Did not hash the singletons and the direct-indexed cells. |

What the references teach:

- No reference keeps a hash of each column. A check of writes is a debug aid, and none of them pays for it in a game that does not run it.
- The tables of each reference keep a column only for a type with data. The hashes need no more shape than the columns.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: take `col_hash` at each `bridge_create` | One shape of storage in each world. | 8 bytes for each table id and type, never read with `validate` off. | Each world pays the hashes, and only a world with `validate` reads them. |
| B. Take `col_hash` only with `validate` on, at `bridge_create` | No memory with `validate` off. A refused allocation fails `bridge_create`, as the other parts do. | Each read of the hashes must run only with `validate` on. | A world pays the hashes only when it checks writes. |
| C. Take the hashes of a table when the table is made | Only the live tables pay. | An allocation at a barrier, in the round. A table made in a round can fail for memory, past `bridge_create`. | A world pays for its live tables, at the cost of an allocation in a round. |
| D. Keep a hash for each table, not for each column | 8 bytes for each table. | The warning can no longer name the column, nor the type. | A world pays less, and a warning names only a table. |

## 5. Overlap

- The stamps of `track_changes` are taken in the same way: only with the flag on, in `make_marks` of `storage_made.c`.
- `storage_validate_scan` and `storage_validate_baseline` already run only with `validate` on.
- `docs/decisions/access_checks.md` keeps `validate` as the check of a raw write past a backend.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Yes | No: an allocation in a round | Yes |
| Scalable | No: grows with the budget, also unused | Yes | Yes | Yes |
| Future-proof | Yes | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | No: memory that nothing reads | Yes | Yes | Yes |
| Explicit | Yes | Yes: the size is stated with the flag | Partly: a failure in a round | No: a warning with no type |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | No: a round can fail for memory | Yes |
| Control | No: the flag does not control the cost | Yes: `validate` controls it | Yes | Yes |

## 7. Tailor

The choices below start from option B, with the need of each.

| Choice | Need |
| --- | --- |
| `make_marks` takes `col_hash` only with `validate` on, as it takes the stamps only with `track_changes` on. | Minimal, Control |
| A refused allocation fails `bridge_create`, and the world is not made. | Deterministic, Explicit |
| A reset of a table clears its row of hashes only when `col_hash` is there. | Explicit |
| The docs state what the hashes cost, and that the cost goes away when `validate` is off. | Explicit |

The structs of the ABI keep each field, and `BRIDGE_ABI` stays at 1.

## 8. Conclusion

Option B, with the choices of *7. Tailor*. Built by PR #121 of v0.12.0.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: B gives the same check at no cost with `validate` off. |
| C | A world with `validate` on whose budget of tables is too large to hash, and few live tables. |
| D | A world where the hashes of each column do not fit, and a warning by table is enough. |

Each other part of the references, and its verdict:

- An archetype is one set of components, as in Unity, Bevy and Mass: In. A table of storage holds one set of components, found by a hash of its bitset.
- Chunks of 16 KiB, as Unity, and chunks of a fixed size, as Mass: Out, by Fast and Control. A table is one block of columns in the column region, so a walk of a table has no step from chunk to chunk. `table_growth` of the world sets how a block grows. It comes back if a block that grows costs more than chunks, in a profile.
- One array for each component and one of entities, as Unity, flecs and Bevy: In. A table has a column for each type with data, and its ids.
- A remove that moves the last row into the hole, as Unity: In. When a row goes, Bridge moves the final row into the hole.
- A chunk made when the others are full, and freed when empty, as Unity: In, in the Bridge form. A block grows by `table_growth`, and an empty table is kept for a time, then freed: `docs/decisions/empty_tables.md`.
- A tag has no column, as flecs: In. Only a toggled tag has a column; for other tags, `column_base` holds `BRIDGE_CARRIED`.
- A graph of tables by add and remove, as flecs, and the `Edges` cache of Bevy: Out, by Minimal and Fast. A move finds its table by one probe of the hash of the bitset. A cache of edges would take memory for each table and type. It comes back if the probe shows in a profile of moves.
- Archetypes that differ only by sparse-set components share a table, as Bevy: In. A type of `BRIDGE_SPARSE_SET` has a table of its own set, and is in no table of an archetype. So it does not split a table.
- A component in a table by default, as Bevy: In. A type states its storage, and `BRIDGE_TABLE` is the table storage.
- The sparse sets of EnTT, with no archetype: Out, by Fast. A walk of a table reads each column with no lookup of an id. Bridge has sparse sets as a storage that a type states: `docs/decisions/sparse_terms.md`.
- A full-owning group of EnTT that keeps its pools in one order: Out, by Minimal. A table already keeps its columns in one order.
- An archetype of Mass that also holds a group set: Out, by Minimal. Bridge has no group.
- A map of Mass from each fragment type to its archetypes: Out: `docs/decisions/empty_tables.md`, *8. Conclusion*, which rejects an index from a component to its tables.
- Tables in one block each, in the shared column region: In. The region has one place for each table, and the table directory gives its block.
- Each empty table freed at the end of each barrier, the old state: Out. Storage keeps an empty table for a time: `docs/decisions/empty_tables.md`.
- `validate` hashes each column after each system, warns on a write with no write term, and runs the systems one at a time: In. That stays as before, and only the memory of the hashes moved.
- `validate` does not scan the singletons and the direct-indexed cells, the old state: Out, by Explicit. It now hashes the cells of each singleton and direct-indexed type: `docs/decisions/access_checks.md`.
