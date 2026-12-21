# The writes of the spans

The question: at a barrier, which spans of a module does storage write again?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*. Built in v0.12.0. Recorded on 2026-12-21.

## 0. Where it sits

Each system of a module has a cached list of the tables that its query matches. The spans of the system are a copy of that list, in the private memory of the module.
A new table or a freed table changes the lists of the systems that match it. The barrier then writes the spans again.
Before v0.12.0, a change of one list made the barrier write each span of the module.

Any project on Bridge with many systems in one module meets this, at each barrier that makes or frees a table.
A solution writes only the spans of the systems whose list changed. The cost of a barrier then grows with the changed lists, not with the systems of the module.

## 1. The problem

- A module with many systems pays a copy of each list when one table comes or goes.
- A list can grow past the place that its spans had. Its new spans must go somewhere else in the span region.
- The span region has a fixed size. A list that moves leaves a hole, and the holes can fill the region.
- When a module publishes for the first time, or after its layout moved, no list has a place yet.
- The code broke the promise of the docs that a barrier writes only its changes.

## 2. What is written

```text
docs/intern/storage/storage_spans.c.md, *Where the spans go*
  "At a barrier, storage writes the spans of a system only when the system reads other tables than it did"
docs/intern/storage/storage_spans.c.md, *A span*
  "A span is 4 bytes, the value of BRIDGE_SPAN_SIZE, whatever the count of terms: the id of a table."
docs/decisions/empty_tables.md, *8. Conclusion*
  "Storage tests a new table against each query once, when it makes the table."
```

## 3. References

These references come from row Q6 of the research reports in `D:/Work/m42/research`, read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Unity Entities, `EntityQueryManager`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-intro.html | Each query is cached. Equal descriptions share one query, found by a hash. Each new archetype is tested against each query. A query caches its chunk list, and a change of chunks makes it old. `EntityQueryMask` tests in O(1) whether an archetype matches, with at most 1024 masks. |
| flecs, `cache_kind`: https://github.com/SanderMertens/flecs/blob/master/docs/Queries.md | A query is cached, uncached, or cached for its cacheable terms. The cache is an addon, `FLECS_CACHED_QUERIES`. Empty tables go in a list apart, unless the query asks for them. |
| Bevy, `QueryState`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/query/state.rs | A query caches its matched tables and archetypes, as a bitset and a list, and whether it is dense. An update looks only at new archetypes, through the component index. A system owns its query state. `query_manual` skips the update. `transmute` and `join` make a new state from one. |
| EnTT, views and groups: https://github.com/skypjack/entt/blob/master/docs/md/entity.md | A view is not cached, and picks its smallest pool when made. A group is cached, and listeners keep it current. An owning group packs its entities at the front of each owned pool. A type has at most one owning group. |
| Unreal Mass, `FMassEntityQuery`: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassEntity/FMassEntityQuery | Each query is cached. The cache updates against a version of the archetype data, with a map from each requirement to its column. |

What the references teach:

- Each reference caches the match of a query to its storage, and updates it when the storage changes.
- No reference copies its cache into the memory of a sandbox. Bridge does, so the copy is a cost that the references do not have.
- The copy of one list does not depend on the other lists. So a barrier can copy only the lists that changed.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a change of any list writes each span of the module | Simple. The spans are packed with no hole. | A barrier copies each list of a module for one change. The docs disagree with it. | Each barrier with a new table costs a copy of each list of each module that reads it. |
| B. Write each list in its place, and each list again when one outgrows its place | Only changed lists, while each fits. | Any list that grows makes the barrier write each list. | Writes for a list that grows cost as A. |
| C. Write a changed list in its place. A list that outgrows its place goes to the end of the spans. Only a full region writes each list again | A barrier copies only the changed lists. Most growths cost one list. | A moved list leaves a hole until the next full write. | A barrier copies the changed lists, and each list again only when the region is full. |
| D. No copy: the module reads the list of storage | No copy at all. | The module reads memory past its own. A guarded backend cannot give it that memory. | A module of each backend could not read its spans. |

## 5. Overlap

- `list_table` and `unlist_table` already mark the record of terms of each system that they change, with `changed`.
- `storage_publish_spans` already runs at each barrier, for each module.
- `docs/decisions/empty_tables.md` keeps an empty table for a time, so a list changes less often.
- No other record decides the writes of the spans.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a copy of each list | Partly | Yes: a copy of each changed list | Yes |
| Scalable | No: grows with the systems of a module | Partly | Yes: grows with the changed lists | Yes |
| Future-proof | Yes | Yes | Yes | No: binds a module to the memory of storage |
| Modular | Yes | Yes | Yes | No: a module reads past its own memory |
| Composable | Yes | Yes | Yes | No: a guarded backend cannot run it |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | Yes: 8 bytes for each system | Yes |
| Explicit | No: the docs say otherwise | Yes | Yes | Yes |
| Portable | Yes | Yes | Yes | No |
| Deterministic | Yes | Yes | Yes: the same changes give the same places | Yes |
| Control | Yes | Yes | Yes: the size of the region stays `spans` of the module | Yes |

## 7. Tailor

The choices build on option C, and each one names the need that it serves.

| Choice | Need |
| --- | --- |
| For each system, storage records the start of its list in `span_at` and the size of its place in `span_room`. It does not read them back from the module. | Explicit, Modular |
| A list that fits in its place goes there. A larger list goes after the last list, and the free end moves past it. | Fast |
| When the end has no room, storage writes each list again from the start. If they still do not fit, the module stops, as before. | Explicit |
| The first publish, and a publish after the layout moved, write each list from the start. | Deterministic |
| A system that picks its lead from a sparse set is written at each publish, since its lead can change with the rows. | Explicit |
| The docs say that a barrier writes only the spans of a system whose list changed. | Explicit |

The cases are `storage-publish-a-shorter-list-stays-in-its-place` and the 3 cases after it, in `tests/shared/cases/storage.toml`.

This changes no field of the ABI structs. `BRIDGE_ABI` keeps the value 1.

## 8. Conclusion

Option C, with the choices of *7. Tailor*. Built by PR #124 of v0.12.0.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: C writes the same spans with fewer copies. |
| B | Never: C costs less when a list grows. |
| D | A backend where a module can read the memory of storage with no copy and no risk to storage. |

For the other parts of the references, the verdicts are:

- Each query of a system is cached, as in Unity, Bevy and Mass: In. A list for each system, with a map from each table to its place, holds the match.
- Equal queries share one cache, as in Unity: Out, by Minimal and Fast. Each system keeps its own spans and its own changed mark, so a shared list still needs a copy for each system. It comes back if a profile shows many systems with equal terms.
- Each new table is tested against each query, as `AddAdditionalArchetypes` of Unity: In. An index from each component to its tables stays Out: `docs/decisions/empty_tables.md`, *8. Conclusion*.
- A cached chunk list that a change of chunks makes old, as in Unity: In, in the Bridge form. A span holds a table id only. The world keeps the row counts and the blocks of each table apart from the spans. Thus a change of rows touches no span.
- `EntityQueryMask` of Unity, a test of whether an archetype matches: Out, by Minimal. A module matches by its terms, and the host matches by `bridge_match`. It comes back if a module must test one table against a query of its own.
- `cache_kind` of flecs, a query that is not cached: In, by kind. A system query is cached. A query of the host, `bridge_match`, walks the tables at its call: `docs/decisions/host_query.md`.
- `FLECS_CACHED_QUERIES` of flecs, the cache as an addon: Out, by Fast and Minimal. The spans are the only way that a system walks, so the cache cannot be left out.
- The list of empty tables apart from the walk, in flecs: Out. An empty table that Bridge keeps is still in the spans, which then do not move: `docs/decisions/empty_tables.md`.
- The bitset and the list of a `QueryState` of Bevy, and `is_dense`: In. Bridge keeps a list and a map of places. A query of sparse sets takes its lead path: `docs/decisions/sparse_terms.md`.
- An update that looks only at the new archetypes, as Bevy: In. Storage tests each new table when it makes it, and never scans again.
- A system owns its query state, as Bevy: In. Each system has its own record of terms.
- `query_manual` of Bevy, a use that skips the update: Out, by Minimal. Storage updates the lists at the barrier only, so a use never updates.
- `transmute` and `join` of Bevy: Out, by Minimal. A module adds a system with the terms that it needs. A host walks any terms with `bridge_match`. It comes back if a module must make a query at run time.
- A view of EnTT that picks its smallest pool: In, for sparse sets. `storage_pick_lead` picks the set with the fewest rows at each publish.
- A group of EnTT that listeners keep current: In, in the Bridge form. The barrier updates each list when it makes or frees a table.
- An owning group of EnTT that packs its entities at the front of its pools: Out, by Minimal. A table already packs each entity of one archetype in its columns.
- The groups of EnTT that are not owning, the one owning group of a type, and the refusal of in-place delete: Out. Bridge has no group.
- The cache of Mass, updated against a version of the archetypes: In, in the Bridge form. Storage updates at each barrier that made or freed a table.
- The map of Mass from each requirement to its column: In. `column_base` gives, for each table, where the column of a type starts.
