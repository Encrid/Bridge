# Terms of sparse sets

The question: how does one query hold more than one term of a sparse set, of `BRIDGE_AND` or of `BRIDGE_NOT`?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for it, in the Queries group.
Revised on 2026-12-11: the owner's item asks that the smallest set lead, so Bridge picks it at each barrier.

## 0. Where it sits

A component of a sparse set is in no table, so a walk reads tables or the entries of one set.
Until now a query held one term of a sparse set that selects, and each other term was optional. A term of `BRIDGE_NOT` of a set was refused.
Many systems need more: a target that is marked and not stunned, or a body that sleeps and is not held.
It matters now, since `BRIDGE_CHANGED` and `BRIDGE_OR` changed the rules of the terms, and each backend walks by them.

## 1. The problem

- The rows of a table and the entries of a set are in different orders. One loop cannot step through both.
- A set is in no table, so the match of a table cannot test it.
- A list of the entities that pass each term costs memory for each row, and a pass at each barrier: need Minimal.
- A walk must give the same rows in the same order on each run: need Deterministic.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "A system walks the rows of tables, or the entries of one sparse set alone. Thus:"
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "In a walk of tables, a component of a sparse set has a base of 0. The module reaches it by the id of the row, through its kept cell."
docs/extern/bridge_abi.h.md, *Storage layouts*
  "A sparse set: the kept cell holds where its index is: a `uint32_t` for each `e`, that holds where the value is, or 0."
docs/extern/bridge_abi.h.md, *Storage layouts*
  "A walk skips a table whose count is 0, and reads a table whose count is its row count with no test of a bit. Else it tests each bit."
docs/intern/abi/abi_term.c.md, *What a query may not ask for*
  "The rows of a table and the entries of a set are in different orders, so one loop cannot step through both."
```

## 3. References

Each link was read on 2026-12-11.

| Reference | Where a sparse component is | How a query of more of them walks |
| --- | --- | --- |
| EnTT, the registry, the order of a walk: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | A pool of its own, out of any archetype | A view walks one pool, the smallest by default, and tests each other pool for each entity. `use<T>()` fixes the pool that leads. |
| flecs, the trait of a sparse component: https://www.flecs.dev/flecs/ComponentTraits.html | Out of the table, but an add or a remove still changes the archetype | Queries work as with a table, and trade speed of a query for speed of an add. |
| Bevy, `StorageType::SparseSet`: https://docs.rs/bevy/latest/bevy/ecs/component/enum.StorageType.html | A set of its own, and still a part of the archetype | The archetype filters, and each entity reads the set. |

What the references teach:

- Where a set is in no archetype, as in EnTT, one set leads. Each other term is a test for each entity.
- EnTT picks the smallest set at each walk, and lets the code fix the one that leads.
- flecs and Bevy keep the set in the archetype, so a table answers for it.
- Bridge keeps a set out of the tables: `docs/extern/bridge_abi.h.md`, *Storage layouts*.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: one term of a set that selects | No change. | A module registers a system for each set, or reads each table with optional terms. | A system for each set, or a read of each table. |
| B. One set leads, or the tables do. The rest of the sets are checked by kept cell, row by row | No memory. A test for each row, as a toggle has one. | The module, or its SDK, tests each row. | One query walks many sets, and the module tests the rows. |
| C. B, where Bridge picks the smallest set to lead at each barrier | Fewer rows to walk. | The span moves with the sizes of the sets. A barrier writes it again each time a size changes. | The walk reads the fewest rows, and the lead can change at each barrier. |
| D. Bridge writes a list of the entities that pass each term, at each barrier | The module walks no row that fails. | Memory and a pass for each row of each set, at each barrier. | The module walks only rows that pass, and each barrier pays for each row of each set. |

## 5. Overlap

- The kept cell of a set already tells, for each entity, whether it is in the set.
- A toggle already makes a walk test a bit for each row.
- The match of an observer already tests the whole set of types of an entity, sets included. Thus an observer needs no change.

Thus option B adds a rule of the terms and a mark of which term leads, and no data.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a walk of each table | Partly: a walk costs the set that the author put first | Yes: a walk costs the smallest set | Partly: a pass at each barrier |
| Scalable | No: a system for each set | Yes | Yes | No: memory for each row |
| Future-proof | No | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Partly | Yes | Yes | Yes |
| Extensible | Partly | Yes | Yes | Yes |
| Minimal | Yes | Yes: no data | Yes: no data, and a pass over the terms at each barrier | No |
| Explicit | Yes | Yes: the order of the terms says which set leads | Yes: a stated rule picks the lead, the smallest set, then the earliest | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes, by size and then order | Yes |
| Control | Yes | Partly: the author picks the lead, but cannot know the sizes at run time | Partly: the author picks the sets, and Bridge picks the lead | No |

## 7. Tailor

Option B is the base. A row states a fork, what was chosen, and why.

| Fork | Decision | Need |
| --- | --- | --- |
| What leads | The tables, when a selecting term names one. Else a term of `BRIDGE_CHANGED` of a set, when it is the first set that selects. Else, at each barrier, the set of `BRIDGE_AND` with the fewest entries; the earliest term wins a tie. | Fast, Deterministic |
| The cost of the pick | A pass over the terms at each barrier, and a visit of the module at each barrier. The walk reads the fewest rows. | Fast |
| The other terms of sets | Each is a test of its kept cell, for each row: not 0 for `BRIDGE_AND`, 0 for `BRIDGE_NOT`. Storage reads them as optional. | Fast, Minimal |
| No term that selects | A query of terms of `BRIDGE_NOT` of sets and optional terms walks each table, as a query of optional terms does. | Explicit |
| `BRIDGE_CHANGED` of a set | Only the term that leads. A set that is tested by row has no column in a table, so a table cannot tell its change. | Explicit |
| `BRIDGE_IDLE_SKIP` | Reads the rows of the spans, before the tests of the rows. | Minimal |
| The schedule | Each term of `BRIDGE_AND` of a set touches it, as now. A term of `BRIDGE_NOT` touches nothing. | Deterministic |
| An observer | No change: it matches the types of the entity, the sets included. More terms of sets, of `BRIDGE_AND` and of `BRIDGE_NOT`, are allowed, as before. | Minimal |
| Which test runs | Code of the module tests the cells, as with toggle bits. Bridge writes no new data. | Minimal |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A pass over the terms at `add_system`, which marks the terms of sets that do not lead. A pass over the terms of each picking system at each barrier. |
| BB-Native | Its SDK walk checks, row by row, the kept cell of each set of `BRIDGE_AND` and `BRIDGE_NOT`, the lead included, since the lead moves. |
| BB-Wasm | The same. |

### The versions

`BRIDGE_ABI` stays 1 while the seam of the modules grows: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.

## 8. Conclusion

Option B is chosen, with the pick of option C, shaped by *7. Tailor*: one set or the tables lead, and the rest are checks by row.
The smallest set leads, as EnTT picks it, so a walk costs the size of the smallest set.

- Option A is rejected: one system per set repeats the code. It stays for a system of one set.
- A lead fixed by the order of the terms is rejected: the sizes change at run time, and the author cannot know them. It comes back if the sizes stop changing after the load.
- Option D is rejected: memory and a pass for each row, at each barrier. It comes back if the tests of rows in the modules cost more than that pass.

flecs and Bevy keep a sparse component in the archetype, so a table answers for it. That is Out.
An attach of a set would move the entity to another table, which a set exists to avoid: Fast.
The tables would also grow with each mix of sets: Scalable.
It comes back if a measure shows that the tests of rows cost more than those moves of tables.

The view packs of EnTT, two pools of one type, and the swap of a storage: Out. A type has one storage layout, which the author states. Need: Explicit. It comes back if one type must be in two storage layouts at once.
A view that a host builds at run time: In, through `bridge_match`: `docs/decisions/host_query.md`. Need: Control.
