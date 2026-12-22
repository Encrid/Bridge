# The exclusive systems

The question: how does the rest of a phase see what a system changed, and how does a system see its own change?
State: decided on 2026-12-12, by `docs/contributing/needs.md`: *8. Conclusion*.
The owner approved the fix on 2026-12-10: an opt-in exclusive system, as Bevy has, that runs alone and whose changes apply at once.

## 0. Where it sits

A system queues its attaches, detaches and destroys, and the barrier after the phase applies them.
So nothing in a phase sees a change of that phase: not the next system, and not the system that made it.
Some work needs the change at once. A spawner makes an entity, sets it up and reads it back in one call.

Any project on Bridge with a chain of structural steps in one frame meets this. Today it splits them over phases.
A solution lets a system run alone and apply each change at its call. Bridge then writes the views again.
It matters now: the release of v0.13.0 queued the changes of an exclusive system, which differs from the approval.

## 1. The problem

- `schedule_run` runs each level of a phase, and `bridge_run_phase` runs the barrier only after the last one.
- A system that runs alone has no way to say so. The scheduler runs any two systems that do not conflict at once.
- An entry of a change only queues. The next line of the system reads the storage as the last barrier left it.
- A change moves rows between tables, so the spans, the row counts and the cells of the module go stale.
- A barrier runs observers, and an observer of the module that calls would enter that instance during its call.
- `m->queue` holds what the module queued, and a module of a shared system has no call that reads it.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *attach and detach*
  "attach queues a component for an entity, with its value."
docs/extern/bridge_abi.h.md, *Spans*
  "A span stays good until the next barrier, and it does not change before then."
docs/extern/bridge_abi.h.md, *Conflicts*
  "Two systems of different modules that conflict in one phase need a pair of the deployment, or a chain of pairs."
docs/contributing/needs.md, *Deterministic*
  "No result depends on the time, on the order of the threads or on an address of memory."
```

## 3. References

The sources below on systems that run alone come from research reports read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Bevy, `&mut World`: `crates/bevy_ecs/src/world/mod.rs:1243`, `crates/bevy_ecs/src/world/deferred_world.rs:23-26` | An exclusive system takes the whole world and runs alone. Each spawn, insert and remove moves the entity at the call. Hooks and observers run inline, with a world that forbids structural changes. |
| flecs, `immediate` systems: `docs/Systems.md:1500-1590` | The system runs with a writable world, and serializes the pipeline. It may not move entities in or out of the table it walks, since that table is locked. |
| Unity Entities, `EntityManager`: `E/Documentation~/concepts-structural-changes.md:36-42` | Each change is a sync point: every scheduled job completes first, and the change applies at the call. |

What the references teach:

- Each one makes the system a point where nothing else runs, before and after.
- Each one applies the change at the call, so the next line sees it.
- None of them lets a change land safely in the middle of a walk of the same table.
- A command buffer of Bevy or Unity cannot be read back. Bridge holds the queue, so it can show it.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. Changes apply after the phase | One barrier for each phase. | A chain of structural steps needs a phase for each step. | One phase for each structural step of a frame. |
| B. An exclusive system runs a whole barrier at each change, in the call | The system sees each change at once. | Observers run inside the call, so an observer of that module enters its instance in a call. | Immediate changes, and observers that re-enter a module. |
| C. The current state: an exclusive system runs alone between two barriers, and its changes queue. A module reads its queue with `queued` | The barrier runs between calls. The rest of the phase sees the changes. | The system never sees its own change. | A system that reads what it will change, and sees it only after its call. |
| D. C, with Bridge placing the exclusive system at the end of its phase | No order to state. | One place only, and a meaning by absence. | C at one fixed place. |
| E. An exclusive system applies each change at its call, and Bridge writes the views again before the entry returns. Observers hear the changes at the barrier after the system | The next line sees each change. No module code runs during the call. | An apply for each change. The module reads its spans and rows again after each change. | The approved exclusive system: create, set up and read back an entity in one call. |

## 5. Overlap

- The barrier already applies the queue, refills the ids and writes the views. An apply is that part of it, with no observer run.
- The conflict rule already demands an order for two systems that conflict, through `before` and `[order]`.
- The levels already put two ordered systems in two levels.
- `queued` already shows the queue. It stays for the shared systems, and gives 0 in an exclusive one.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Partly: a phase for each step | No: a barrier and an observer run for each change | Yes | Yes | Partly: an apply for each change, paid only by the system that asks |
| Scalable | Yes | No | Yes | Yes | Yes: the apply costs its change, and the views of the modules that changed |
| Future-proof | No | Partly | Partly: the next line never sees the change | Partly | Yes |
| Modular | Yes | Yes | Yes | Yes | Yes |
| Composable | Yes | No: re-entry into a module | Yes | Partly: two exclusive systems at one end | Yes: no module code runs in the call |
| Extensible | No | Yes | Partly | Partly | Yes |
| Minimal | Yes | No | Yes | Yes | Yes: the apply of a barrier, and no new entry |
| Explicit | Yes | Partly | Yes | No | Yes: the place is stated by orders, and each change applies at its call |
| Portable | Yes | No: re-entry breaks a backend that forbids it | Yes | Yes | Yes: the accessors of both backends read the header at each access |
| Deterministic | Yes | Partly | Yes | Yes | Yes: one system runs, and its changes apply in the order of its calls |
| Control | Partly | Yes | Partly | No | Yes |

## 7. Tailor

Each choice below refines option E, with the need it serves.

| Choice | Need |
| --- | --- |
| `run` is a field of the statement of a system: `BRIDGE_RUN_SHARED` or `BRIDGE_RUN_EXCLUSIVE`. Zero is unset, and refused. | Explicit |
| It conflicts with every other system of the phase. So each pair needs an order, by `before` or by `[order]`, as any conflict does. | Explicit, Deterministic |
| Ordered against all, it is alone in its level, and runs by itself on the calling thread. | Deterministic |
| A barrier runs before its level, so it sees each change of the levels before. Another runs after, so the levels after see its changes. | Explicit |
| The six entries of a change apply before they return, in an exclusive system. | Explicit |
| The apply rewrites the views as a barrier would. The module reads them again after each change. | Explicit, Portable |
| The apply runs no observer. Each observer gets the changes of the call, in order, at the barrier after the system. | Composable, Portable |
| The apply keeps the scratch arena, the log and the count of barriers. Thus a change number and an offset of the call stay good. | Deterministic |
| The apply turns no asked type into a slot. `find` keeps its rule: a slot never appears in a call. | Explicit |
| A fault of an apply counts at the barrier after the system, as any fault of a barrier. | Minimal |
| Each of the two barriers runs whole and counts in `barriers`, also with nothing to apply. A phase with an exclusive system thus makes three barriers. Such a barrier still drains the logs, settles the failures and frees the scratch arena of each module that ran. Its cost grows only with the modules that ran. | Explicit, Scalable |
| An observer may not be exclusive: it already runs at the barrier. | Minimal |
| `queued` stays: a shared system reads what it will change, and an exclusive system reads 0. | Control |

`BRIDGE_ABI` stays 1: no layout and no entry changes.

| Backend | What it needs |
| --- | --- |
| BB-Native | No cache of the header, a span, a row count or a cell across an entry call of a change. Its accessors already read the header at each access. |
| BB-Wasm | The same. `bridge_wasm.wat` already reads the header at each access. |
| Bridge-Host | Nothing. |

## 8. Conclusion

Option E, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: `BRIDGE_RUN_SHARED` keeps it for each system. |
| B | Each backend states that a module can be entered while it is in a call, and a case needs an observer before the next line. |
| C | A deployment where the apply of each change costs more than a phase can give. `queued` already gives the read of the queue. |
| D | A deployment that wants exclusive systems with no order to state, at a cost it accepts. |
| E, with a skip of a barrier that has nothing to apply | A measure where the barriers around exclusive systems with no change cost a round more than its work. |

The references give two more behaviors, each with its verdict:

- `auto_insert_apply_deferred` of Bevy, a sync point that Bevy adds between two ordered systems: Out, by Fast and Explicit. Bridge applies the changes of the shared systems at the barrier after the phase. A system that must see a change at once states `BRIDGE_RUN_EXCLUSIVE`, and Bridge applies each change at the call. A barrier that Bridge adds between levels would cost each round, and it is not stated. It comes back if the later levels of a phase must see the changes of shared systems, and exclusive systems cost more there.
- `DelayedCommands` of Bevy, changes that apply after a time: Out, by Deterministic and Modular. A measure of time is no result. A module keeps the tick when a change is due in a component, and makes the change at that tick. It comes back if many modules must wait for a count of ticks, and each one keeps its own count.

Other behaviors of the references, with their verdicts:

- Exclusive access from a thread other than the caller, as Unity gives: Out. An exclusive system runs on the calling thread, and a host streams data in between two phases. Need: Deterministic. It comes back if a host must write the world while a phase runs.
- Ids that a command buffer maps at playback, and commands that run a query at playback, as Unity gives: Out. `spawn` gives the final id at once, and a system runs after the barrier instead. Need: Explicit. It comes back if a module must queue more spawns than its block of `spawns` holds.
- Sync points that flecs places from the access of the terms: Out. One barrier ends a phase, and two surround an exclusive system. Need: Explicit. It comes back if a measure finds barriers that a finer placement saves.
- The room left for queued changes, which a module reads: In, `changes_left` of the header: `docs/extern/bridge_abi.h.md`, *bridge_header_t*. Need: Explicit.
