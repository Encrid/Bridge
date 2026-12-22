# The read of one value

The question: how does a host read one component of one entity, named by its id?
State: decided on 2026-12-12. The owner approved it, and `docs/contributing/needs.md` settles its form: *8. Conclusion*.

## 0. Where it sits

Between two phases, an inspector, a save or the net reads the world for the host.
An inspector shows one entity, its selection, and the net reads the entities of a frame by id.
No function of the host reads one entity. So a tool walks each table, and each id of each table, to find one row.
`docs/decisions/host_api.md` gave this read the verdict In, by Fast, and left it with no function.
A solution copies one component of a named entity, and tells if the entity holds it.

## 1. The problem

- A read by table costs a walk of each table with a row, for one entity.
- A type out of the tables, as a sparse set, gives each of its cells, and the host then looks for its id.
- A tag has no bytes. The host must still learn if the entity holds it.
- A toggle keeps its value while it is off. A host must learn its state, as a query of a module skips it.
- A dead id, an entity without the type, and a call that cannot read must give different results.
- `bridge_write` attaches a whole value. So a tool reads the value, changes a field, and writes it back.

## 2. What is written

```text
docs/decisions/host_api.md, the verdicts
  "A read of one component of one entity by its id, as Bevy, flecs and
  EnTT give: In, by Fast."
  "A write of one field by its path: Out. `bridge_write` attaches a whole
  value, so the host reads the value, changes the field, and writes it."
docs/extern/bridge.h.md, *Reading the world*
  "A pointer that a read gives points into the shared memory, with no copy."
  "It is good until the next call that changes the world"
docs/extern/bridge.h.md, *bridge_read_list*
  "`id`, the entity, 0 for a singleton."
docs/contributing/needs.md, *Explicit*
  "When a part cannot give a stated value, it says so."
```

## 3. References

These references come from the sources under `D:/Work/m42/research`, read on 2026-12-12.

| Reference | What it does |
| --- | --- |
| flecs, `ecs_get_id`: `research/scratch_flecs/src/entity.c:1590` | A pointer to the value, or null when the entity lacks it. A dead entity fails a check, "invalid entity". |
| flecs, `ecs_is_enabled_id`: `research/scratch_flecs/src/entity.c:2109` | A second call tells if a toggled component is on. `ecs_get_id` gives the value in both states. |
| Bevy, `World::get`: `research/scratch/bevy/crates/bevy_ecs/src/world/mod.rs:1342` | An `Option<&T>`. A despawned entity and a missing component both give `None`. |
| EnTT, `registry::try_get`: `research/src/entt/src/entt/entity/registry.hpp:898` | A pointer, or null when the pool does not hold the entity. An invalid id is the caller's fault. |
| Unity Entities, `EntityManager.GetComponentData`: `research/src/unity_entities/entities/package/Unity.Entities/EntityManager.cs:416` | A copy of the value. It throws for a dead entity, and for a type with no fields. |
| Unity Entities, `EntityManager.IsComponentEnabled`: `research/src/unity_entities/entities/package/Unity.Entities/EntityManager.cs:3031` | A second call tells the state of an enableable component. |

What the references teach:

- Each of them reads one value by entity and type, at the cost of a look in an index.
- flecs, EnTT and Bevy give a pointer into their storage. Unity gives a copy.
- flecs and Unity tell a dead entity apart from a missing component. Bevy does not.
- flecs and Unity give a toggled value in both states, and tell the state with a second call.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a walk of the tables and the cells | No new function. | A walk of the world for each entity. Each tool writes the same search. | An inspector that slows as the world grows. |
| B. A pointer into the shared memory, as `bridge_read_column` gives, and a result for the state | No copy, as flecs, EnTT and Bevy do. | The pointer dies at the next write. So a tool that reads, changes and writes copies it first. | Each tool copies, and a stale pointer reads bytes of another row. |
| C. A copy into a buffer of the host, as Unity gives, and a result for the state | The value stays good across writes. The tool changes its copy and writes it with `bridge_write`. | One copy of the size of the type. A buffer too short must be refused. | A read that a tool can keep, and a state in one result. |
| D. As B or C, with a second function for the state of a toggle, as flecs and Unity do | Each function does one job. | Two calls, and two claims of the world, for one entity. | A host that forgets the second call shows an off value as on. |

## 5. Overlap

- `get_value` of `src/storage/storage_value.h` already finds the value of an entity for each layout.
- `storage_has_type` of `src/storage/storage_holders.c` already tells if a live entity holds a type, a tag too.
- `is_on` of `src/storage/storage_view.h` already reads the bit of a toggle for one row.
- `bridge_read_list` already reads one entity by id, 0 for a singleton, with the same claim of the world.
- No function of the host reads one value of one entity.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a walk for each entity | Yes | Yes: one look and one copy | Partly: two calls |
| Scalable | No: it grows with the world | Yes | Yes | Yes |
| Future-proof | Yes | Partly: tied to the layout of the shared memory | Yes: a copy holds for any storage | Yes |
| Modular | Yes | Yes | Yes | Yes |
| Composable | No: each tool writes the search | Partly: the pointer dies at a write | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | Yes: one function and one constant | No: two functions for one read |
| Explicit | Partly | Yes | Yes | Partly: an off value reads as a plain value |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes |
| Control | Yes | Partly: the bytes belong to the modules | Yes: the host owns its copy | Yes |

## 7. Tailor

Option C is the base. Each choice below names the need that decides it.

| Choice | Need |
| --- | --- |
| The function is `bridge_read_value`, with the world, the id, the index of the type and a `bridge_buffer_t`. The other reads name what they give, as `bridge_read_cells`. | Explicit |
| A held type gives 1. A live entity without the type gives 0. | Explicit |
| The result is `BRIDGE_READ_OFF`, 2, a constant of `include/bridge.h`, for a toggle that is off. Bridge still copies the value. | Explicit, Minimal |
| A dead id, not 0, gives `BRIDGE_READ_DEAD`, 3, and copies nothing. A selection dies at run time, and that is no fault of the caller. So it gets a result of its own, as `BRIDGE_WRITE_SKIPPED` of `bridge_write` does. -1 stays for a wrong call. | Explicit, Composable |
| The id 0 names a singleton, as `bridge_read_list` names it. Another id of a singleton gives -1, and 0 of another type gives -1. | Composable |
| A singleton that no module set gives 0, and copies nothing, as a live entity without the type does. | Explicit |
| A buffer too short for the type is refused with -1, and Bridge writes no byte into it. The check comes first, so a dead id with a short buffer gives -1 too. A null `at` copies nothing, so a host learns only the state. | Explicit, Control |
| A tag has no bytes to copy. Its result tells only if the entity holds it. | Minimal |
| A type of `BRIDGE_MESSAGE`, or an index past the list, gives -1. | Explicit |
| `bridge_read_list` keeps -1 for a dead id. Its result is a released contract, so this record does not change it. | Future-proof |
| The read claims the world as each read of `docs/extern/bridge.h.md`, *Reading the world*, does, and changes nothing. | Deterministic |

The signature is new, and no struct changes. So `BRIDGE_HOST_ABI` stays 1.

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: the verdict of `docs/decisions/host_api.md` asks for a read by id. |
| B | A profile that shows the copy of large values as a cost that matters. |
| D | A tool that reads the states of many toggles in one call, which one call for each entity does not give. |
| `bridge_read_list` with a dead result of its own | A host that reads the lists of an entity that dies at run time, and must tell that from a wrong call. That change takes its own pull request and its own record. |
