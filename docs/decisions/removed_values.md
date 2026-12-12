# Removed values

The question: how does an observer read the value of a component that a barrier removed from an entity?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. It is item D3 of the coverage list.

## 0. Where it sits

An observer that hears `BRIDGE_ON_LEAVE` gets the id of the entity, and nothing more.
By the time it runs, the barrier has moved the row, so the component it watched is gone.
Cleanup code needs that value: Bridge-Unreal must release the actor that a removed component points to.
Today a module keeps its own copy of each value it may need to clean up, which doubles its state.

A solution keeps each removed value of the barrier until the observers of that barrier have run, and hands it to them.

## 1. The problem

- `BRIDGE_ON_LEAVE` names an entity whose row, or whose component, no longer exists.
- A destroyed entity has no row at all, so `bridge_entity_t` gives nothing to read.
- A detach removes the cell at once, so a module that must release a resource needs a copy of its own.
- A copy kept by the module goes stale when another module writes the value in place.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *observe*
  "An observer reads ids, and not rows: *bridge_entity_t*. An id that names nothing was destroyed."
docs/extern/bridge_abi.h.md, *observe*
  "| `pad` | 4 bytes of padding. |"
```

## 3. References

Each link was read on 2026-12-11.

| Reference | When the observer runs | What it reads |
| --- | --- | --- |
| Bevy, the lifecycle events: https://docs.rs/bevy/latest/bevy/ecs/lifecycle/index.html | `Remove` is "Triggered when a component is removed from an entity and not replaced, before the component is removed." | The value: the event runs "before the component is removed, so you can still access the component data". |
| EnTT, the signals of a storage: https://github.com/skypjack/entt/wiki/Entity-Component-System | "Listeners for destruction signals are invoked **before** components have been destroyed." | The value, through the registry. |
| flecs v4.2, type hooks (`ecs_type_hooks_t`): https://www.flecs.dev/flecs/structecs__type__hooks__t.html | The `on_remove` hook runs after the observers, before the destructor is invoked. | The value, through the entity. |
| Unity Entities 1.3, cleanup components: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/components-cleanup.html | No observer: "when you destroy an entity that contains one, Unity removes all non-cleanup components instead". | The cleanup component, which the module filled: "The entity still exists until you remove all cleanup components from it." |

What the references teach:

- Bevy, EnTT and flecs run the observer while the value still exists, so cleanup reads it in place.
- Unity has no observer, and keeps a copy that the module made: Bridge has that already, as `BRIDGE_ON_DESTROY_KEEP`.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: ids only, and a husk of `BRIDGE_ON_DESTROY_KEEP` for cleanup | No change. | A detach leaves nothing to read. A husk needs a type of its own, and a module copies its state there. | Cleanup only through a husk, and nothing to read at a detach. |
| B. Keep the old rows in their tables until the observers ran, then compact | No copy. | Each table must defer the removal of a row, and its rows move after the observers. A new row cannot take the place. | The old value in place, and each table with a second pass of removal. |
| C. Before the rows move, the barrier copies the values of the terms of each observer that hears `BRIDGE_ON_LEAVE`, and its list carries them | The rows move as today. The values fit where the list fits. | One copy for each observer that hears the entity leave. | Each observer of a leave reads the value that went, and storage stays as it is. |
| D. Run the observers inside the barrier, before the rows move | The value is still in place. | An observer would run in the middle of a barrier, while storage is half applied. Its own changes would meet a world in change. | The value in place, read by observers that see half a barrier. |

## 5. Overlap

- The barrier already walks each entity that it changes, to find what it leaves: `docs/decisions/list_fields.md` marks the blocks of each value that goes there.
- The list of an observer already lies in the span region, so a removed value can follow the triggers.
- The cell of a list belongs to the entity that holds it, and the accessor reaches it only through a live coordinate. So a removed value gives the count of a list, and not its items.
- `pad` of `bridge_trigger_t` is unused, so it can name where the removed values of the trigger lie.

- The barrier tells each observer before it moves a row, so the old values are still in place at that point.

Thus option C adds one field of `bridge_trigger_t`, and a record of values beside the list of an observer.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Partly: each table compacts twice | Yes: a copy only for an observer of `BRIDGE_ON_LEAVE` | Yes |
| Scalable | Yes | Partly | Yes: the copies grow with the triggers, which the span region bounds | Yes |
| Future-proof | No | Partly | Yes | No |
| Modular | Partly: each module keeps its own copies | Yes | Yes | Partly |
| Composable | Partly | Yes | Yes | No: an observer sees a world in change |
| Extensible | No | Yes | Yes | Yes |
| Minimal | No: a husk type for each cleanup | No: a second removal in each table | Yes: one field | Partly |
| Explicit | No: a detach leaves nothing | Yes | Yes: each trigger states where its values lie, or 0 | Partly |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes: each value is the one of the start of the barrier | Partly: what an observer sees depends on where the barrier stopped |
| Control | Yes | Partly | Yes: the `spans` of the module | Partly |

## 7. Tailor

Option C is the base. Each row below is one fork, with what was chosen and the need it serves.

| Fork | Decision | Need |
| --- | --- | --- |
| What is kept | For each trigger of `BRIDGE_ON_LEAVE`, the value of each term that the entity held at the start of the barrier. A tag has no bytes. | Explicit |
| What is not | An attach that replaces a value stays an attach: the observer hears `BRIDGE_ON_ATTACH`, and reads the new value. | Minimal |
| When | The barrier tells its observers before a row moves, so it copies the values from where they are. | Fast |
| The field | `pad` of `bridge_trigger_t` becomes `removed`: where the values of the trigger lie in the private memory, or 0. | Explicit |
| The values | At `removed`, a mask with a bit for each term, then each term in order, at a multiple of 8. A missing value reads as zeros. | Explicit |
| The room | The records come after the triggers, in the spans of the module. The approval bounded them by `changes`, but they lie in the spans, so the spans bound them. The pending room of the observer shrinks so that its triggers and values fit. The module stops when its list outgrows the spans, as today, so no new budget is needed. | Minimal |
| Lists inside | The copy holds the bytes of the value in the row: the count of a list, and the items in its room there. The items in a heap block stay out: `docs/decisions/list_fields.md`, *The place of the cell*. | Explicit |
| A husk | `BRIDGE_ON_DESTROY_KEEP` stays, for state that must outlive the barrier. | Modular |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | For each trigger of `BRIDGE_ON_LEAVE`, one copy of the values of the terms, and one into the list. A barrier with no such trigger copies nothing. |
| BB-Native | `removed` in place of `pad` in `bridge_trigger_t`, and a reader of the mask in the SDK. |
| BB-Wasm | The same, in the SDK. |
| Bridge-Host | Nothing. |
| Bridge-Unreal | Its cleanup reads the old value, in place of its own copies. |

### Snapshots

The values live in the list of one barrier, so a snapshot between steps holds none.

## 8. Conclusion

The record chooses option C, with *7. Tailor*: the barrier copies the values that an entity leaves with, and the trigger says where they lie.

- Option A is rejected: a detach leaves nothing to read. It comes back if no observer reads a value that leaves, and the copy costs too much.
- Option B is rejected: each table would remove its rows twice. It comes back if the values grow too large to copy into the spans.
- Option D is rejected: an observer would see a world in change. It comes back if an observer must run before the change applies.

One choice differs from the approval. The approval bounded the values by `[budget] changes`.
They lie in the spans of the module, so the spans bound them, and the pending room of the observer shrinks to fit.
When its list outgrows the spans, the module stops at that barrier, with this reason:

```text
module '<module>' is stopped: the list of its system or observer '<name>' no longer fits in its spans of <bytes> bytes
```
