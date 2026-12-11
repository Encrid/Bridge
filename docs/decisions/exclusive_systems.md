# The exclusive systems

The question: how does the rest of a phase see what a system changed, and how does a module read what it queued?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A system queues its attaches, detaches and destroys, and the barrier after the phase applies them.
So nothing in a phase sees a change of that phase: not the next system, and not the module that queued it.
Some work needs the change at once. A spawner makes entities that the next system walks, or a step builds what the rest reads.

Any project on Bridge with a chain of structural steps in one frame meets this. Today it splits them over phases.
A solution runs a system alone at a stated place, and applies its changes before the next one. A module also reads its own queue.

## 1. The problem

- `schedule_run` runs each level of a phase, and `bridge_run_phase` runs the barrier only after the last one.
- A system that runs alone has no way to say so. The scheduler runs any two systems that do not conflict at once.
- `m->queue` holds what the module queued, on the side of Bridge, and the module has no call that reads it.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *attach and detach*
  "attach queues a component for an entity, with its value."
docs/extern/bridge_abi.h.md, *Conflicts*
  "Two systems of different modules that conflict in one phase need a pair of the deployment, or a chain of pairs."
docs/contributing/needs.md, *Deterministic*
  "No result depends on the time, on the order of the threads or on an address of memory."
```

## 3. References

The reports in `D:/Work/m42/research` hold these sources, read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Bevy, exclusive systems: https://docs.rs/bevy/latest/bevy/ecs/system/trait.ExclusiveSystemParam.html | A system that takes `&mut World` runs alone. Its changes apply at once, and the schedule applies the deferred commands of the others at sync points. |
| flecs, `immediate` systems: https://github.com/SanderMertens/flecs/blob/master/docs/Systems.md | The system runs with a writable world, and serializes the pipeline. It may not move entities of the table it walks. |
| Unity Entities, structural changes: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/concepts-structural-changes.html | Each change through `EntityManager` is a sync point: every scheduled job completes first. |

What the references teach:

- Each one makes the system a point where nothing else runs, before and after.
- None of them lets a change land in the middle of a walk of the same table.
- A command buffer of Bevy or Unity cannot be read back. Bridge holds the queue, so it can show it.

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The current state: changes apply after the phase | One barrier for each phase. | A chain of structural steps needs a phase for each step. |
| B. An exclusive system applies each change at the call, as Bevy | The system sees each change at once. | The barrier runs inside a call of the module. An observer of that module would enter an instance in a call, and spans change under a walk. |
| C. An exclusive system runs alone in its level, with a barrier before it and after it. A module reads its queue with an entry | The barrier runs between calls, as now. The rest of the phase sees the changes. The module sees its queue at any time. | Two barriers for each exclusive system, when there is work. |
| D. C, with the exclusive system placed by Bridge at the end of its phase | No order to state. | One place only, and a meaning by absence. |

## 5. Overlap

- The barrier already runs between phases and after `bridge_write`, and does nothing for a world with no work.
- The conflict rule already demands an order for two systems that conflict, through `before` and `[order]`.
- The levels already put two ordered systems in two levels.
- `find` already shows how an entry joins `bridge_entries_t`.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Partly: a phase for each step | No: a barrier for each change | Yes: a barrier only where stated | Yes |
| Scalable | Yes | No | Yes | Yes |
| Future-proof | No | Partly | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | No: re-entry into a module | Yes | Partly: two exclusive systems at one end |
| Extensible | No | Yes | Yes | Partly |
| Minimal | Yes | No | Yes: the code of a barrier, and one entry | Yes |
| Explicit | Yes | Partly | Yes: the place is stated by orders | No |
| Portable | Yes | No: re-entry breaks WebAssembly | Yes | Yes |
| Deterministic | Yes | Partly | Yes: a stated place, and no other system at once | Yes |
| Control | Partly | Yes | Yes | No |

## 7. Tailor

Each choice below refines option C, with the need it serves.

| Choice | Need |
| --- | --- |
| `run` is a field of the statement of a system: `BRIDGE_RUN_SHARED` or `BRIDGE_RUN_EXCLUSIVE`. Zero is unset, and refused. | Explicit |
| It conflicts with every other system of the phase. So each pair needs an order, by `before` or by `[order]`, as any conflict does. | Explicit, Deterministic |
| Ordered against all, it is alone in its level, and runs by itself. | Deterministic |
| A barrier runs before its level, so it sees each change of the levels before. Another runs after, so the levels after see its changes. | Explicit |
| A barrier with no work does nothing, so an exclusive system in a quiet phase costs a test. | Fast |
| An exclusive system still queues its changes, and walks spans that stay as they were during its call. | Portable, Minimal |
| An observer may not be exclusive: it already runs at the barrier. | Minimal |
| A new entry `queued` copies the queue of the module into its scratch arena. Each change gives the entity, the slot, the kind and the value. | Explicit, Minimal |
| `queued` gives the bytes of the queue, and copies only into a room that holds them all. A module then asks again with more room. | Control |

The `run` field takes the statement to 48 bytes, and `queued` is the 11th entry. `BRIDGE_ABI` stays 1, since nothing ships against the seam yet.

| Backend | What it needs |
| --- | --- |
| BB-Native | `run` in its copy of the statement. `queued` after `find`, as the 11th item of its entry list, with its name and its function pointer. |
| BB-Wasm | The same in the SDK, and the import `queued` that the load checks. |
| Bridge-Host | Nothing. |

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: `BRIDGE_RUN_SHARED` keeps it for each system. |
| B | A backend where a module can be entered while it is in a call, and storage that a walk can see change. |
| D | A deployment that wants exclusive systems with no order to state, at a cost it accepts. |
