# The match of a query by the host

The question: how does a host learn which entities pass the terms of a query, between two phases?
State: decided on 2026-12-12, by `docs/contributing/needs.md` and the choice of the owner, A plus B for the access of the host: *8. Conclusion*.

## 0. Where it sits

The owner placed the save, the inspector and the net in the host, as parts of Bridge-Host.
For their access, the owner chose host functions, plus the entry `find` for modules: `docs/decisions/host_api.md`.
The host functions of that choice describe types, read tables, cells and text, list systems, and match queries.
`include/bridge.h` has each of them but the match. So an inspector cannot show what a query, or a system, walks.
A solution hands the host those entities, by the rules that a system follows.

## 1. The problem

- The host lists the terms of a system with `bridge_system_terms`, but cannot run them.
- A host that runs terms itself copies the rules of a walk: Or groups, the lead of a sparse set, and row tests.
- Each copy of the rules can drift from those of Bridge. The inspector then shows a world that no system sees.
- `bridge_list_tables` hides the tables of sparse sets, so a host cannot walk a sparse set as a system does.
- No system runs between two phases, so a match there has no last run for `BRIDGE_CHANGED`.

## 2. What is written

```text
docs/decisions/host_api.md, *8. Conclusion*
  "The functions C4, C6, C8 and C9 come with what they show: the id ranges, each kind of term, the net, and the messages."
docs/extern/bridge.h.md, *Reading the world*
  "A tool of the host reads the world between two phases: a save, an inspector or the net."
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "A system walks the rows of tables, or the entries of one sparse set."
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "The module, or the walk of its SDK, runs the tests of the rows, as it tests the bits of a toggle. Bridge does not."
```

## 3. References

Rows Q1, Q6, Q9 and D3 of the reports in `D:/Work/m42/research` give the sources, read on 2026-12-12.

| Reference | What a tool outside the systems runs |
| --- | --- |
| Bevy Remote Protocol, `world.query`: https://docs.rs/bevy/latest/bevy/remote/builtin_methods/index.html | A JSON request of components, `option`, `has`, `with` and `without`. It gives each matched entity, with the values asked. |
| flecs, the REST query and `ecs_query_init`: https://github.com/SanderMertens/flecs/blob/master/docs/FlecsRemoteApi.md | A query of the Flecs Query Language. An uncached query keeps no state, and searches the index of components at each run. |
| Unity Entities 1.3, `EntityManager.CreateEntityQuery`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-create.html | A query object that the main thread makes. Each query is cached, and each new archetype is tested against it. |
| Unreal 5.8, Mass `FMassEntityQuery`: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine | A query of fragments with `All`, `Any`, `None` and `Optional`. It is cached, and a new archetype bumps a version. |

What the references teach:

- Each engine gives its tools the same terms that its systems use, with And, Not, Optional and Any.
- Bevy gives a tool entities, not tables. flecs gives tables of entities.
- A cached query costs at each new archetype, even while no tool reads it. An uncached query costs only when it runs.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: the host runs the terms on `bridge_list_tables` and `bridge_table_types` | No new function. | Each host copies the rules of a walk. It cannot walk a sparse set, whose table it never sees. | Inspectors that drift from the systems, and no match of a sparse set. |
| B. `bridge_match`: terms in, the ids of the matched entities out, by the rules of a system | One rule, in Bridge. A sparse set walks as for a system. No state between calls. | A call walks each row of the walk, and tests each term on it. | A host that shows what a system of the same terms walks. |
| C. B, with the ids of the matched tables in place of entities | The output is small. | The host must still test each row for a sparse term, and cannot reach the table of a set. | A host that keeps half of the rules of a walk. |
| D. A cached query of the host, kept up to date at each barrier | A call reads a ready list of tables. | A query costs at each new table, while no tool reads it. The host must free it, and a budget bounds it. | A faster repeated match, for a cost in each round. |

## 5. Overlap

- `storage_has_type` already tells whether an entity carries a type, for a table, a set, a direct-indexed type and a singleton.
- The rules of the walk live in `storage_pick_lead`, `terms_match` and the row tests of the target lists: `docs/intern/storage/storage_targets.c.md`.
- Those functions read the terms of a system that storage keeps. A match of the host has no such terms, and keeps none.
- `bridge_system_term_t` already names a term by the index of its type, so a host can hand back the terms of a system.

Thus option B adds one walk over the rows, with the same rules, and reuses the test of a carried type.
It reuses `bridge_system_term_t` as its term, so no second form of a term exists.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Partly: each host tests each table | Yes: one walk, with no copy of the world | Partly | Yes |
| Scalable | Yes | Yes: a call costs only when the host makes it | Yes | No: each new table costs, in each round |
| Future-proof | No: each new rule of a walk needs each host to follow | Yes | Partly | Yes |
| Modular | Partly | Yes | Partly | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Partly | Yes | Partly | Yes |
| Minimal | Yes in Bridge, No in each host | Yes: one function and one struct | Partly | No: a handle, a free and a budget |
| Explicit | No: the rules hide in each host | Yes: each refused term is named | Partly | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: tables by id, rows in order | Yes | Yes |
| Control | Yes | Yes | Yes | Partly: one more budget |

## 7. Tailor

Option B is the base. Beside each choice stands its need.

| Choice | Need |
| --- | --- |
| Like each read, the match claims the world, so it runs only between two phases. | Explicit, Deterministic |
| The terms are those of `bridge_system_terms`, so a host hands back the query of a system with no change. | Minimal |
| The operators are And, Not, Optional and groups of Or. | Explicit |
| Changed is refused, since nothing ran since a last match of the host. | Explicit |
| Target terms are refused, since the form of a host term carries no reference. | Explicit |
| The scheduler alone reads `access`, so the match ignores it. | Minimal |
| Bridge picks the walk as for a system, and a set with no entry gives no entity. | Explicit, Minimal |
| Bridge runs every test of a row, for sets as well, so the host does no test of its own. | Explicit |
| Toggle bits stay the host's to test, as they stay the module's. | Explicit |
| The storage layouts that a term may name are those of `add_system`. | Explicit |
| The ids come in walk order, and the result counts them all, beyond the room too. | Deterministic, Minimal |
| A refusal names the term in a record. | Explicit |
| `[budget] terms` bounds a host query, as it bounds a system. | Control |
| Nothing is kept between calls: no handle, no free, no budget. | Minimal, Scalable |

An optional term changes no match. The host may still state it, so the query of each system hands back whole.
A host that matches at each frame pays one test per term and row at each frame.
`docs/extern/bridge.h.md`, *bridge_match*, states the walk and the refusals.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | `bridge_match` and `bridge_match_t`. One walk over the rows of the matched tables, or of the set that leads. |
| BB-Native | Nothing: the entry is a function of the host. |
| BB-Wasm | Nothing. |
| Bridge-Host | Its inspector calls `bridge_match` for `world.query`. |

### The versions

The seam of the host is still open, so `BRIDGE_HOST_ABI` stays 1: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`bridge_match_t` is new, and no struct of the seam changes.

## 8. Conclusion

Option B, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | A host that must run a rule of its own, which no system follows. |
| C | A host that reads only whole tables, with no sparse set, and needs the smallest output. |
| D | A profile that shows the repeated match of one query as a cost that matters. |

The record covers C6 of `docs/decisions/host_api.md`, and the kinds of term of three items:

- Q2, the terms of `BRIDGE_OR`: taken, in groups of two members or more.
- Q1, `BRIDGE_CHANGED`: refused, since a host has no last run. It comes back on the condition below.
- E3, the target terms: refused, since `bridge_system_term_t` has no field. It comes back on the condition below.

The behaviors of *3. References* that the tailor answers:

- Bevy's `with`, `without`, `option` and `has`: `BRIDGE_AND`, `BRIDGE_NOT` and `BRIDGE_OPTIONAL`. Bevy gives values too; the host reads them with `bridge_read_column` and `bridge_read_cells`.
- flecs and Mass `Any`: a group of `BRIDGE_OR`.
- The cache of Unity, flecs and Mass: option D, which comes back on its condition.
- `BRIDGE_CHANGED` comes back if a host must see the changes since its own last match. The host would then keep a mark of its own.
- A target term comes back if an inspector must list what a system with a target term walks. `bridge_match_t` would then carry the fields.
