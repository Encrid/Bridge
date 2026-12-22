# The observers

The question: how does a module hear what a barrier made of an entity, and when does it run?
State: `observe` came first. On 2026-12-21, the audit of the references weighed it against `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A module must react when an entity gets or loses a component, for example to make or free a resource of the host.
A system walks rows in a phase, but a walk in each round to find what changed costs each round.
An observer gets a list of the entities that a barrier changed, and runs only when that list is not empty.
No record states the events, the time of the run, and the order of observers. `docs/decisions/removed_values.md` gives only the values that an entity leaves with.

## 1. The problem

- An event must tell what happened to an entity in the frame of the whole query, not only of one type.
- An observer must run at a time that each module sees in the same order, on each run.
- What an observer queues is a change too, so a chain of observers needs a bound.
- Two observers can write the same type, so their order must be stated.
- A module must be able to read a value that a detach or a destroy took.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *observe*
  "An observer has no phase: it runs at the barrier that applied its trigger, after the barrier wrote the spans."
  "A write in place raises no event. To have a new value heard, attach it."
  "What an observer queues applies at the next barrier. Thus a chain of three observers takes three barriers."
docs/extern/bridge_abi.h.md, *Conflicts*
  "Two observers that conflict at the barrier follow the same rules."
docs/extern/bridge.h.md, *Observer passes*
  "observer_passes is the most barriers that one call of the world runs in a row."
docs/decisions/removed_values.md, *8. Conclusion*
  "the barrier copies the values that an entity leaves with, and the trigger says where they lie."
```

## 3. References

The read of 2026-12-21 took these references from Unreal Engine 5.9.0, and from the copies in `D:/Work/m42/research`.

| Reference | What it does |
| --- | --- |
| flecs, `include/flecs.h:1887-1909`, `docs/ObserversManual.md:98-126,1478,2199` | Events `OnAdd`, `OnRemove`, `OnSet`, a monitor of a query that an entity enters or leaves, `OnTableCreate`, `OnTableDelete`, and custom events. |
| flecs, `docs/ObserversManual.md:585,813,965,1097,1673,1860` | Observers of several events and several terms, filter terms, variables, `yield_existing` and fixed sources. |
| flecs, `docs/ObserversManual.md:2593` | `emit` calls the observers at once. The commands of an observer finish before its caller goes on. |
| Bevy, `crates/bevy_ecs/src/observer/distributed_storage.rs:207-216`, `centralized_storage.rs:27-35,119-127` | An observer is a component on an entity of its own. It is global, for a component, for an entity, or for both. |
| EnTT 4.0.0, `docs/md/entity.md:344-364` | `on_construct`, `on_destroy` and `on_update` signals that run at once, inside the call that changes the storage. |
| Unreal Mass 5.9.0, `MassObserverRegistry.h:69-73`, `MassEntityTypes.h:688-718` | Observer processors for `AddElement`, `RemoveElement`, `CreateEntity` and `DestroyEntity`, registered for each type. No set. |
| Unreal Mass 5.9.0, `MassObserverManager.h:257-259`, `MassObserverNotificationTypes.h:382-386` | A lock buffers the notes, so a locked remove observer cannot read the data. A creation context holds the notes until each entity is whole. |
| Unity Entities | No observer. A system reads the change filters and the order versions. |

What the references teach:

- flecs and EnTT call the observers inside the change, so an observer sees a world in change.
- Mass buffers the notes under a lock, and then loses the removed values.
- Each reference that has observers hears add and remove. Only flecs hears a set, and an enter or a leave of a query.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. No observer: a system walks and compares | No new API. | A walk in each round, for few changes. | The cost of a round grows with the rows, not with the changes. |
| B. Observers inside the change, as flecs and EnTT | An observer runs before its caller goes on. | It sees a world in change, and the order depends on the threads. | A result that depends on the order of the calls. |
| C. The current state: observers at the barrier. Each gets a list of the entities, and their events against its terms. | Each observer sees a whole world, in one order. | A change is heard one barrier late. A chain takes one barrier for each link. | Lists that each run gives in the same order. |

## 5. Overlap

- `docs/decisions/removed_values.md` gives the values of `BRIDGE_ON_LEAVE`.
- `docs/decisions/messages.md` gives `BRIDGE_ON_MESSAGE`.
- `docs/decisions/change_detection.md` gives `BRIDGE_CHANGED` for a write in place, which no observer hears.
- No other part runs code of a module at a barrier.

## 6. The needs

| Need | A | B | C |
| --- | --- | --- | --- |
| Fast | No: a walk in each round | Yes | Yes: a call only with a list that is not empty |
| Scalable | No | Yes | Yes: the cost grows with the changes |
| Future-proof | Yes | Partly | Yes |
| Modular | Yes | No: one module runs inside the change of another | Yes |
| Composable | Yes | Partly | Yes |
| Extensible | Yes | Yes | Yes |
| Minimal | Yes | Yes | Yes: one entry and four events |
| Explicit | Partly | Partly | Yes: each event is stated against the terms |
| Portable | Yes | Yes | Yes |
| Deterministic | Yes | No | Yes |
| Control | No | No | Yes: `observer_passes` |

## 7. Tailor

Option C is the base. The column on the right names the need that decides each choice.

| Choice | Need |
| --- | --- |
| Four events: `BRIDGE_ON_ENTER`, `BRIDGE_ON_ATTACH`, `BRIDGE_ON_LEAVE` and `BRIDGE_ON_MESSAGE`, as a mask. An event is stated against the terms of the observer. | Explicit, Minimal |
| An observer has one term at least, and can hear several events. | Explicit |
| An observer runs at the barrier of its trigger, once the spans are written. | Deterministic |
| What it queues applies at the next barrier. `observer_passes` bounds the barriers of one call. | Deterministic, Control |
| Two observers that conflict follow the rules of systems: `before` in a module, a pair of the deployment between modules. | Deterministic |
| A trigger of `BRIDGE_ON_LEAVE` carries the values that the entity held: `docs/decisions/removed_values.md`. | Explicit |
| A write in place raises no event: `BRIDGE_CHANGED` finds it. | Fast |

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a system with `BRIDGE_CHANGED` stays for a write in place. |
| B | A need of an observer that runs before its sender goes on, which `docs/decisions/messages.md` gives Out. |

The verdicts on the behaviors of *3. References* follow, each with its need. An Out names the condition that brings it back.

- `OnAdd`, `OnRemove` and the monitor of flecs: In, as `BRIDGE_ON_ATTACH`, `BRIDGE_ON_ENTER` and `BRIDGE_ON_LEAVE`. Need: Explicit.
- Custom events of flecs: In, as messages and `BRIDGE_ON_MESSAGE`. Need: Explicit.
- `OnSet` of flecs: Out: `docs/decisions/change_detection.md`, *8. Conclusion*. Need: Fast.
- `OnTableCreate` and `OnTableDelete` of flecs: Out. A table is no contract of a module, and a kept table comes and goes by a setting. Need: Modular. It comes back if a module must keep state for each table.
- Observers of several events and several terms, of flecs: In. Need: Explicit.
- Filter terms of flecs, a term that triggers nothing: Out. Each term of an observer can trigger, and the observer reads the events of each trigger. Need: Minimal. It comes back if an observer must hear one type and only read another.
- Variables of an observer, of flecs: Out: `docs/decisions/target_terms.md`, *8. Conclusion*. Need: Minimal.
- `yield_existing` of flecs, which hears the entities that match at its creation: Out. A system of the module walks the rows that exist. Need: Minimal. It comes back if a module must hear them before its first phase.
- Fixed sources of an observer, of flecs: Out. The observer tests the id of its trigger. Need: Minimal.
- `emit` of flecs and the signals of EnTT, which run at once: Out, as option B. Need: Deterministic.
- The nested queues of flecs, which finish before their caller goes on: Out. Each queue of an observer applies at the next barrier, up to `observer_passes`. Need: Deterministic.
- An observer on an entity of its own, of Bevy: Out. An observer is a slot of its module, which owns it. Need: Modular.
- Global observers and observers for a component, of Bevy: In, through `BRIDGE_ON_MESSAGE` and the terms. Need: Explicit.
- An observer of one entity, of Bevy: Out. The observer tests the id. Need: Minimal. It comes back if many observers each watch one entity, and the tests cost more than a list for each entity.
- The observer processors of Mass for each type, and their operations: In, as above. A destroy is a leave. Need: Explicit.
- A remove observer of Mass that reads the data: In: `docs/decisions/removed_values.md`. Need: Explicit.
- The lock of Mass, under which a remove observer loses the data: Out. Bridge always copies the removed values. Need: Explicit.
- The creation context of Mass, which holds the notes until each entity is whole: In. An observer runs after the barrier applied each change. Need: Deterministic.
- No set observer in Mass: In, Bridge has none either: a write in place raises no event. Need: Fast.
- The added and removed filters of Mass, through observers: In. Need: Explicit.
- Observers that conflict follow the rules of systems: In, as *7. Tailor* states. Need: Deterministic.
