# The edits that change nothing

The question: what does `bridge_write` give when one of its attaches, detaches or destroys names an entity that the edit cannot change?
State: decided on 2026-12-12, by `docs/contributing/needs.md` and the approval of the owner: *8. Conclusion*.

## 0. Where it sits

A host writes the world with `bridge_write`: a save that loads, an inspector, or the net that applies a frame.
The id of an edit can be dead by then. Another tool destroyed the entity, or a frame came late.
The barrier then changes nothing for that edit, and the call still gives 0.

Before this record, the inspector of Bridge-Host answered "done" for such an edit, and nothing happened.
A host can check an id first with `bridge_read_value`, which gives `BRIDGE_READ_DEAD` for a dead id.
But a check before the call misses an edit after a destroy of the same id in the same list, as option D does.
A solution tells the host, at the call, that an edit of the list changed nothing.

## 1. The problem

- An attach, a detach or a destroy of a dead id gives 0, as an edit that applied.
- A husk stays as it was for an attach and for a destroy, and the call gives 0 too.
- An edit after a destroy of the same id in the same list changes nothing, and gives 0.
- Only the fold of the barrier knows each of these cases. A check at the call misses the last one.
- The result 1 already means that the call refused the list, or that a toggle found no row.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *destroy*
  "A destroy of a dead id is nothing."
docs/extern/bridge_abi.h.md, *attach and detach*
  "An attach or a detach of a dead id is nothing."
docs/extern/bridge_abi.h.md, *A husk*
  "An attach to a husk, and a destroy of a husk, is nothing, as for a dead id."
docs/extern/bridge.h.md, *bridge_write*
  "The result is 0 when each edit applied, and 1 when none did."
  "It is 1 too, with a record, when a toggle edit names an entity with no row of the type. The other edits apply."
docs/contributing/needs.md, *Explicit*
  "When a part cannot give a stated value, it says so."
```

## 3. References

The references below on skipped writes come from research copies read on 2026-12-12.

| Reference | What it does |
| --- | --- |
| flecs, `flecs_assert_entity_valid`: `research/scratch_flecs/src/entity.h:18` | An add to an entity that is not alive fails a check of `ECS_INVALID_PARAMETER`, "invalid entity". |
| EnTT, `registry::emplace`: `research/src/entt/src/entt/entity/registry.hpp:567` | An assert, "Invalid entity". A release build does not check. |
| Bevy, `World::despawn`: `research/scratch/bevy/crates/bevy_ecs/src/world/mod.rs:1574` | It gives `false` and writes a warning when the entity does not exist. `World::get_entity_mut` gives a `Result`. |
| Bevy, `EntityCommands::try_insert`: `research/scratch/bevy/crates/bevy_ecs/src/system/commands/mod.rs:1619` | A queued insert of a despawned entity is silent. The plain `insert` goes to the error handler of the world. |
| Unity Entities, `AssertEntitiesExist`: `research/src/unity_entities/entities/package/Unity.Entities/EntityComponentStoreDebug.cs:299` | The `EntityManager` throws "The entity does not exist" for a destroyed entity. |

What the references teach:

- Each of them tells the caller of an immediate write that the entity is gone. None of them gives a silent success.
- flecs, EnTT and Unity stop the call. Bevy gives a result and goes on, and its queued writes report at the apply.
- Bridge applies its edits at a barrier, as Bevy applies commands. So the fold, and not the call, knows each case.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: 0, and the edit is nothing | No change. | The host cannot tell an edit that applied from one that did not. | Each tool of the host trusts a result that can be false. |
| B. The call refuses the whole list when an edit names a dead id, as flecs, EnTT and Unity do | The host learns of it, and nothing applies. | One late id drops a whole frame of the net. The call sees no husk, and no destroy earlier in the list. | A host filters ids that it cannot check, and a frame fails for one id. |
| C. The fold counts each such edit. The other edits apply, and the call gives a result of its own, with a record of the count | Exact for each case of *1. The problem*. One barrier, and the check of the whole list stays first. | One counter for each module, raised on a path that the fold already takes. | The host knows that the list applied in part, and a record says how many edits changed nothing. |
| D. As C, but the call checks each id against the index before the barrier | No change in the fold. | It misses an edit after a destroy in the same list, and an edit that a change of another module makes void. | A result that is right for most lists and false for some. |
| E. The call writes the place of each edit that changed nothing into an array of the host | The host knows which edits. | A new parameter changes the signature, so `BRIDGE_HOST_ABI` changes. | Each host passes an array for a rare case. |

## 5. Overlap

- `foldable` of `src/storage/storage_change.h` already gives `FOLD_SKIP` for a dead or destroyed entity, and `FOLD_HUSK` for a husk.
- `fold_change` already counts `unhanded` of the module on the same path, and a record tells it after the barrier.
- `bridge_apply_toggles` already gives 1 with a record when a toggle changes nothing, and lets the others apply.
- No other part tells the host what a barrier left undone.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes | Yes: an add on the path of a skip | Partly: a look in the index for each edit | Yes |
| Scalable | Yes | Yes | Yes | Yes | Yes |
| Future-proof | No: a host learns nothing | Partly | Yes | No: wrong when a list grows | Partly: the signature changes |
| Modular | Yes | Yes | Yes | Yes | Yes |
| Composable | Yes | No: a tool must know what the others destroyed | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | Yes: one value and one record | Yes | No: a parameter for a rare case |
| Explicit | No: a success that is not one | Partly: blind to husks | Yes | Partly | Yes |
| Portable | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes | Yes |

## 7. Tailor

Option C is the base. Each choice below names the need that settles it.

| Choice | Need |
| --- | --- |
| The result is `BRIDGE_WRITE_SKIPPED`, 2, a constant of `include/bridge.h`. So 0 and 1 keep their meaning. | Explicit, Future-proof |
| The fold counts an attach, a detach or a destroy of `FOLD_SKIP` or `FOLD_HUSK` in `skipped` of the module. A send is no entity edit, so it does not count. | Explicit |
| The call sets `skipped` to 0 before it queues the list. The fold counts from where the list begins, after the changes that an earlier call left. So the count is of the list alone. | Deterministic |
| After the barrier, one record of the level `BRIDGE_WARN` gives the count. The module does not fail, since the world changed under it. | Explicit, Minimal |
| A refusal of the list still gives 1. A toggle that finds no row still gives 1, since it was there first. Else a skipped edit gives 2. | Explicit |
| A detach of a component that the live entity lacks still gives 0. The entity is there, and it carries what the edit asked. | Minimal |

No field of a struct changes, and the signature stays. So `BRIDGE_HOST_ABI` stays 1.

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a success that is not one breaks Explicit. |
| B | A host that must have its list apply whole or not at all, and can name each id that it holds as alive. |
| D | A barrier that cannot count in its fold, such as a fold that runs on a backend. |
| E | A tool of the host that must know which edit changed nothing, and cannot find it from the record. |
