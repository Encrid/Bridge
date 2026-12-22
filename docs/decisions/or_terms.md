# Or terms

The question: how does one query match the entities that carry one component of a group, or another?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for an or of terms, as flecs, Unity Entities and Bevy give one.

## 0. Where it sits

A query of Bridge matches a table that carries each component of `BRIDGE_AND`, and none of `BRIDGE_NOT`.
Many systems act on one of a set of components. A light is a point, a spot or a sun, and a shape is a box or a sphere.

Today such a module registers a system for each member. Or it reads each table with `BRIDGE_OPTIONAL` terms, and skips most of them.
A solution gives a query a group of terms of which a table carries one at least, matched once for each table.
It matters now, since `BRIDGE_OR` is a new item of `enum bridge_oper`, which BB-Native and BB-Wasm must know.

## 1. The problem

- A query of `BRIDGE_OPTIONAL` terms alone matches every table, and its system reads them all.
- A system for each member repeats the code, and each system costs a slot of `[budget] systems`.
- A match for each row costs a check for each row: need Fast.
- The scheduler must know each component that the system can touch: need Deterministic.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "Each term is a component that the matched entity itself carries."
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "A query whose terms are all of `BRIDGE_OPTIONAL` matches each table of an archetype, and its walk reads each one."
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "Bridge refuses another term at `add_system`, by its number. An observer walks nothing, thus these rules do not apply to it."
docs/extern/bridge_abi.h.md, *Conflicts*
  "A term of `BRIDGE_NOT` touches nothing."
docs/intern/storage/storage_inside.h.md, *What storage is made for*
  "A term names one type: no pairs, no wildcards, no or-terms."
```

## 3. References

Each link was read on 2026-12-10.

| Reference | How a group is written | How the code finds the member |
| --- | --- | --- |
| flecs v4.2, the queries: https://www.flecs.dev/flecs/Queries.html | `EcsOr` on each term before the last of the chain. `Position, Velocity \|\| Speed`. | The chain is one field: `ecs_field_id` gives the member. |
| flecs, `validator.c`: https://raw.githubusercontent.com/SanderMertens/flecs/master/src/query/validator.c | The terms of a chain have one source. The last term of a query cannot be `EcsOr`. | - |
| Unity Entities 1.3, a query: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-create.html | `WithAny`, `EntityQueryDesc.Any`: the chunk carries one of them at least. | `ArchetypeChunk.Has`, once for each chunk. |
| Bevy 0.20.1, `AnyOf`: https://docs.rs/bevy/latest/bevy/ecs/query/struct.AnyOf.html | `AnyOf<(&A, &B)>`: one of them at least. | Each item is an `Option`. |
| Bevy 0.20.1, `Or`: https://docs.rs/bevy/latest/bevy/ecs/query/struct.Or.html | `Or<(...)>` of filters. | - |
| EnTT v4.0.0, the registry: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | No group in a view. `any_of` checks one entity. | - |

What the references teach:

- flecs and Unity match a group once for each table or chunk, and the code checks once for each table which member it has.
- flecs marks the members with one operator, and its last member ends the chain with another one. That gives one term two meanings.
- No reference counts a member as touched only when the table carries it. Each one gives the access of each member to its scheduler.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a system for each member, or optional terms | No change. | A slot of `systems` for each member, or a walk of each table. | A system for each member, or a walk of each table with optional terms. |
| B. An operator `BRIDGE_OR`. Adjacent terms of it are a group, and a table matches when it carries one of them at least | One check for each table. The module reads `column_base`, as for `BRIDGE_OPTIONAL`. | One more operator. | One system walks each table that carries a member, and reads which member by its cell. |
| C. As flecs: `BRIDGE_OR` on each member but the last | The same match as B. | The last member has an operator that means `BRIDGE_AND` alone, and something else after an or. | The match of B, with one operator that means two things. |
| D. A field of a group number in `bridge_term_t` | Two groups can be adjacent. | The padding of the term changes meaning. Two ways to write one query. | Adjacent groups, and two ways to write each query. |

## 5. Overlap

- `BRIDGE_OPTIONAL` already lets a module find, for each table, whether a column is there: the cell in `column_base` is 0 or not.
- The match of a table already runs once for each system, when storage makes the table. A group adds a test to it, and no pass.
- The scheduler already counts each term that is not `BRIDGE_NOT` as touched, with its access.

Thus option B adds the test of the group to the match, and nothing else.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a walk of each table, or many systems | Yes: a test for each table, when storage makes the table | Yes | Yes |
| Scalable | No: a system for each member | Yes | Yes | Yes |
| Future-proof | Partly | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Partly | Yes | Yes | Yes |
| Minimal | No | Yes: one item | Partly | No: a new field |
| Explicit | Yes | Yes: each member states the operator | No: one term has two meanings | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes |

## 7. Tailor

Option B is the base. Each row is a fork: the choice, and the need that settles it.

| Fork | Decision | Need |
| --- | --- | --- |
| The operator | `BRIDGE_OR`, 5. Each member of a group states it. | Explicit |
| A group | The terms of `BRIDGE_OR` that follow one another. A term of another operator ends it. A query can have more groups, with a term between them. | Minimal |
| A group of one term | Refused: it would mean `BRIDGE_AND` under another name. | Explicit |
| The match | A table matches when it carries one member at least, and the other terms hold. Storage tests it once, when it makes the table. | Fast |
| Which member | The module reads the cell of each member in `column_base`. 0 is a member that the table does not carry. | Minimal |
| A toggle | A table that carries the column matches, as for `BRIDGE_AND`. The module reads the bits. | Minimal |
| A sparse set, a singleton, direct-indexed | Refused as a member, of a system and of an observer: a group selects tables. A walk of a sparse set has no group. | Explicit |
| The schedule | Each member counts as touched with its access, also in a table that does not carry it. | Deterministic |
| An observer | An entity enters when it carries a first member and the other terms hold, and leaves when its last member goes. An attach of a member, while the entity matches, raises `BRIDGE_ON_ATTACH`. | Explicit |
| A swap in one barrier | An entity that loses one member and gets another raises `BRIDGE_ON_ATTACH`, and no leave and no enter, since it matches before and after. | Explicit |
| `BRIDGE_CHANGED` | No member is of `BRIDGE_CHANGED`, since a term has one operator. A group and a term of `BRIDGE_CHANGED` can be in one query. | Minimal |
| `BRIDGE_IDLE_SKIP` | A group selects rows, as a term of `BRIDGE_AND` does. A system whose only selecting terms are a group can skip when idle. | Explicit |

The refusals of a group are new reasons of `add_system` and `observe`. The document of the header quotes them.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A test in the match of a table, for each group. A check of the groups at `add_system` and `observe`. Nothing in a round. |
| BB-Native | `BRIDGE_OR` comes with the new `bridge_abi.h`. The SDK passes the operator on, and needs no other change. |
| BB-Wasm | The same. |

### The versions

The module seam is open, so `BRIDGE_ABI` keeps 1: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.

## 8. Conclusion

Option B is chosen, shaped by *7. Tailor*: the operator `BRIDGE_OR`, and a group of adjacent terms.

- Option A is rejected: a system for each member repeats the code, and optional terms walk each table. It comes back for a group whose members are of a sparse set, which no table carries.
- Option C is rejected: one term with two meanings breaks Explicit. It comes back if `bridge_term_t` must map each term of flecs one to one.
- Option D is rejected: a new field, and two ways to write one query. Two groups with no term between them are one group. It comes back if two such groups must stay two groups.

Each other form of the references gets a verdict here:

- The terms of a chain of flecs have one source: In, and Bridge does it. Each member tests the walked entity. A target term has no `BRIDGE_OR`, so no group follows a reference.
- `any_of` of EnTT tests one entity: In, through the SDKs. `BRIDGE_HAS` of each member tests one entity in each storage kind: `docs/decisions/module_api.md`.
- `AddAdditionalQuery` of Unity, a union of whole descriptions: Out, by Minimal. A system has one query, and a group joins single types. Two descriptions are two systems. It comes back once systems hold two queries or more.
- `OrFrom`, `AndFrom` and `NotFrom` of flecs, over the components of a type: Out. A term names one type, so a query states each type it reads: Explicit. It comes back if a query must follow a list of types that changes after the load.
- Bevy keeps the access of a query in a normal form, and proves that two queries share no entity: Out, by Deterministic and Minimal. Each member counts as touched in each table, so two systems with one member type in common never run at once. It comes back if a measure finds that this order costs more than the proof would.
