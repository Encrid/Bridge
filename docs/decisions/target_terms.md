# Terms on the target of a reference

The question: how does a query test the components of the entity that a reference field names?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for it, in the Entities group.

## 0. Where it sits

A reference field holds the id of another entity: `docs/decisions/entity_references.md`.
Each term of a query tests the entity that the walk reaches. No term can test the entity that a field names.
Thus a module that wants an item of a player walks each item, reads the owner and tests it, row by row.
It matters now, since the index of references holds each field that clears or cascades, and its values change only at a barrier.

## 1. The problem

- A reference is a value, not a part of the archetype. A table cannot tell whether the owner of each row is a player.
- The target can be in any table, and it can move between tables at each barrier.
- A list of ids costs memory for each entity that passes, and one more walk for each barrier: need Minimal.
- A field that a system writes in place can change between barriers. A list that a barrier made would then be stale.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "Each term is a component that the matched entity itself carries."
docs/extern/bridge_abi.h.md, *bridge_entity_t*
  "To follow a reference costs two loads. For a relation that a system walks in each phase, use a query."
docs/extern/bridge_abi.h.md, *References*
  "Bridge sees a new id only through an attach. So `add_system` and `observe` refuse a term that writes a type that holds references."
docs/decisions/sparse_terms.md, *8. Conclusion*
  "one set or the tables lead, and the rest are checks by row."
```

## 3. References

Each link was read on 2026-12-11.

| Reference | How a term reaches another entity | What it caches |
| --- | --- | --- |
| flecs, query variables: https://www.flecs.dev/flecs/Queries.html | `SpaceShip, (DockedTo, $Location), Planet($Location)`: one term fills the variable with the target, and the next tests it. | Terms with variables are not cached. |
| flecs, up traversal, same page | A term with `up` follows a relationship, `ChildOf` by default, until a root. With no target that has the component, the term does not match. | The results of a traversal are cached by a cached query. |

What the references teach:

- The target is a variable of the query, filled by one term and tested by the next.
- With no target, a term that asks for a component does not match.
- flecs evaluates a variable for each entity, since a value is no archetype.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: the module follows the field, row by row | No change. | Each module repeats the test, and the scheduler does not know what it reads. | Each module tests its rows, and the schedule misses what it reads. |
| B. A term follows a field, and Bridge writes the ids that pass each term, at each barrier | The module walks only what passes. The list holds until a barrier comes. | Memory for each id that passes, and a pass at each barrier. | A system walks only the ids that passed at the last barrier. |
| C. B, written as a bit for each row of the spans | No ids: the spans stay. | A bit for each row of each table, also for the rows that fail. The module still tests each row. | The spans stay, and the module still tests each row. |
| D. A table for each target, as a pair of flecs | The archetype answers. | A table for each owner breaks Scalable, as `docs/decisions/entity_references.md` found. | The archetype answers, and the tables grow with the targets. |

## 5. Overlap

- The lists of the observers are written at each barrier, after the spans, in the private memory. A list of ids is the same.
- The index of references already holds each field that clears or cascades. Those fields change only at a barrier.
- A system that picks its lead already keeps its module on the work list: `docs/decisions/sparse_terms.md`.

Thus option B adds two operators, a pass at each publish and no new region.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: each row loads the target | Yes: the module walks only the ids that pass | Partly: the module still tests each row | Yes |
| Scalable | Yes | Yes: the pass grows with the rows of the matched tables | Partly: bits for each row | No |
| Future-proof | No | Yes | Partly | No |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Partly | Yes | Yes | Partly |
| Minimal | Yes | Yes: one list for each such system | No | No |
| Explicit | No: the test hides in code | Yes: the term states the field and the component | Yes | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the order of the walk | Yes | Yes |
| Control | Yes | Yes | Yes | No |

## 7. Tailor

Option B is the base. Each row below names a fork, the choice and the need behind it.

| Fork | Decision | Need |
| --- | --- | --- |
| The operators | `BRIDGE_TARGET_AND`, 6, and `BRIDGE_TARGET_NOT`, 7. `slot` is the component to test on the target. | Explicit |
| The field it follows | The nearest term before it that tests the walked entity. `field` of the term, which was padding, numbers the reference of that type. | Explicit, Minimal |
| The number of a field | The fields that clear or cascade, in the order of the descriptor, structs and arrays flattened: 0, 1 and on. | Explicit |
| A field that keeps | Refused. A system can write it in place, so a list of the barrier could be stale. | Deterministic |
| The term it follows | Of `BRIDGE_AND`, on a type with such a field. Else Bridge refuses it. | Explicit |
| No target | A cleared field, or a stale id, has no component. `BRIDGE_TARGET_AND` fails, and `BRIDGE_TARGET_NOT` passes, as in flecs. | Explicit |
| What the list holds | The ids that pass the tables or the lead set, each other term of a sparse set, and each target term. | Fast |
| A toggle | Bridge tests no bit, on the walked entity or on the target. A system writes a bit between barriers. | Deterministic |
| `BRIDGE_CHANGED` | Refused in a system with a target term. The changes of a target do not reach the columns that the walk filters. | Explicit |
| An observer | Refused. An observer matches by the types of the entity that triggered it. | Explicit |
| The order | The tables of the walk in their order, then their rows. | Deterministic |
| `BRIDGE_IDLE_SKIP` | Skips the system when its list is empty. | Fast |
| The room | Past the spans, beside the observer lists. An overflow stops the module, as for an observer. | Explicit |
| The schedule | A target term touches its component, as a term does, with its access. | Deterministic |
| The query slot | `spans` holds how many ids, and `at` where they begin: 8 bytes each. | Minimal |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | Checks at `add_system`. At each barrier, a pass over the rows of the matched tables of each such system, and a visit of its module. |
| BB-Native | The new operators and `field`. Its SDK walk reads the ids of a system with a target term, and reaches each entity through the entity index. |
| BB-Wasm | The same. |

### The versions

`BRIDGE_ABI` stays 1, since the module seam only grows: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`field` takes the place of `pad` of `bridge_term_t`. A module that wrote 0 there states no field, as before.

## 8. Conclusion

Option B is chosen, shaped by *7. Tailor*: a term follows a field that clears or cascades, and Bridge lists the ids that pass.

- Option A is rejected: each module repeats the test, and hides what it reads. It comes back if a test of a target must read a value that changed since the barrier.
- Option C is rejected: a bit for each row, and the module still tests each one. It comes back if most rows pass, so that the ids cost more memory than the bits.
- Option D is rejected: a table for each target breaks Scalable. It comes back if the targets of a relation are few and fixed, such as a handful of teams.

The behaviors of *3. References* beyond one hop:

- flecs `up`, a walk up to a root: Out. A walk of each level for each row, at each barrier, grows with the depth, which breaks Fast. A hierarchy module can copy to a child what it needs of its parent. It comes back if a project must test a component at any depth, and those copies cost more than the walk.
- A flecs variable that later terms test: In for one target. Each target term after one term of the walked entity tests the same target, so it can test several components. A term that follows a field of the target is a second hop: Out, with the walk up to a root.
- Fixed sources, a match by equality or by name, scopes, and a printed plan of a query, as flecs gives: Out. A term names a type, and a target term follows one field. Need: Minimal. It comes back if many modules repeat one of these tests in their walks.
