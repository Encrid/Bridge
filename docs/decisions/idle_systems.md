# The idle systems

The question: when does Bridge skip a system that has no row to walk?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A system walks the tables that its query matches, and the rows of a table change only at a barrier.
When each matched table is empty, the call finds nothing to do, and still costs a call into the module.
In WebAssembly a call is the dearest step of a walk. A deployment of many systems pays it for each system that waits for rows.

Any project on Bridge with systems for entities that are not there yet meets this, in each phase.
A solution lets a system state that it skips a phase with no row to walk. A count kept by Bridge tells it at no cost.

## 1. The problem

- `schedule_run_job` calls each system of a job, with rows or not.
- Nothing tells the scheduler whether the tables of a query hold a row, short of a walk of each one.
- Some systems do more than walk, for example spawn the first entity. Bridge cannot tell such a system from the others.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *add_system*
  "A system with no term runs one time in each run of its phase."
docs/extern/bridge_abi.h.md, *Spans*
  "A span stays good until the next barrier, and it does not change before then."
docs/contributing/needs.md, *Explicit*
  "Each value and each behavior is stated, by the part that knows it."
```

## 3. References

Each reference below was read on 2026-12-10 for the research reports in `D:/Work/m42/research`.

| Reference | What it does |
| --- | --- |
| flecs, `EcsEmpty`: https://github.com/SanderMertens/flecs/blob/master/docs/Systems.md | A system whose query matches no table is skipped, by default. |
| Unity Entities, `RequireForUpdate` and `RequireMatchingQueriesForUpdate`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-isystem.html | Opt-in. The system runs only when each required query, or any query, has an entity. Filters are ignored: one test of a count for each query. |
| Bevy, `Populated`: https://docs.rs/bevy/latest/bevy/ecs/system/struct.Populated.html | Opt-in, by a system parameter. A system whose `Populated` query is empty is skipped. |

What the references teach:

- Two of three make the skip a choice of the system's author, since only the author knows the work beyond the walk.
- Each tests a count that exists, and none walks the tables to find out.
- Unity ignores filters: a chunk with entities counts, even if each of them is disabled.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: each system runs | Nothing to state. | A call for each system that has nothing to do. | Each system runs, also with nothing to do. |
| B. Bridge skips each system whose matched tables are empty, as flecs | No statement. | A system with work beyond its walk stops running, and its author has no say. | Each system whose tables are empty skips, also one with work beyond its walk. |
| C. A system states `idle`: it runs, or it skips a phase with no row. Bridge counts the matched tables that hold a row | The author decides. One test of a count for each system. | One more field in the statement of a system. | The author chooses, and a skip costs one test of a count. |
| D. A setting of the deployment that turns B on or off | One field for all. | The deployment does not know the work of each system. | One switch for the deployment, which does not know the work of each system. |

## 5. Overlap

- `list_table` and `unlist_table` already walk the records of terms when a table comes or goes.
- `storage_end_publish` already walks each table whose rows changed, at each barrier.
- `schedule_is_due` already decides whether a system runs in a level, and the accounts of a level ask it again.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a call for nothing | Yes | Yes: one test of a count | Yes |
| Scalable | No: the calls grow with the systems | Yes | Yes: only a table that fills or empties moves a count | Yes |
| Future-proof | Yes | Partly | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | No: a module that needs the call breaks | Yes | No: one setting for every module |
| Extensible | Yes | No | Yes | Partly |
| Minimal | Yes | Yes | Yes: 4 bytes of a statement | Yes |
| Explicit | Yes | No: a skip that nothing states | Yes | Partly: the deployment states it for the author |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes: rows change only at a barrier | Yes |
| Control | Partly | No | Yes | Partly |

## 7. Tailor

Each choice below builds on option C and names its need.

| Choice | Need |
| --- | --- |
| `idle` is a field of the statement: `BRIDGE_IDLE_RUN` or `BRIDGE_IDLE_SKIP`. Zero is unset, and `add_system` refuses it. | Explicit |
| A skip needs a term that selects, to wait for: `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR`. Else `add_system` refuses it. | Explicit |
| A system is idle when the tables of its spans hold no row: a table of an archetype, or the table of a sparse set. | Fast, Deterministic |
| Rows of a toggle count whether on or off, as Unity ignores filters. The bits are the module's to test. | Minimal |
| Each record of terms counts its tables with rows. A table that fills or empties at a barrier changes the count of each record that lists it. | Fast, Scalable |
| An idle system gets no turn, no place and no call. Its failures, its writes and its profile count nothing. | Deterministic |
| An observer runs for what it heard, so `idle` is not one of its fields. | Minimal |

The statement of a system grows by 4 bytes, to 44. No module ships against the seam yet, so `BRIDGE_ABI` keeps the value 1.

| Backend | What it needs |
| --- | --- |
| BB-Native | `idle` in its copy of `bridge_system_statement_t`, and in the call that states a system. |
| BB-Wasm | The same in the SDK. |
| Bridge-Host | Nothing. |

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: `BRIDGE_IDLE_RUN` keeps it for each system that wants it. |
| B | A module ABI where a system states its work beyond the walk some other way. |
| D | A deployment that must turn every skip off at once, such as a debug run. |

Behaviors of the research that step 3 and the table leave open:

- Unity runs a system when each of its required queries has an entity, or any of them: Out, by Minimal. A system has one query, so all and any are the same. It comes back if a system gets more than one query.
- Run conditions, states, a rate and a fixed step, of Bevy, Unity, flecs and Mass: Out, by Modular, Minimal and Deterministic. The host calls each phase at its own rate, a fixed step too: `docs/extern/bridge.h.md`, *bridge_run_phase*. A system tests a singleton of state, and returns. Bridge reads no clock, since a measure of time is no result. It comes back if those calls with nothing to do show in a profile.
- A system that a tool turns off and on, as Unity and Mass do: In, by Control. A tool turns a system off with no change of its module. `docs/decisions/system_switch.md` builds it.
- One run of one system, outside its phase: Out. A system runs in its phase, where the scheduler orders it against the others: Deterministic. It comes back if a tool must run one system alone. A pause of each system is a host that does not call the phase.
