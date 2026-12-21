# The calls of a profile

The question: what does `bridge_profile` count for a system, and where do the 3 us of an idle phase go?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*. Built in v0.12.0. Recorded on 2026-12-21.

## 0. Where it sits

`bridge_profile` gives a row for each system and observer: its name, its count of runs and its time.
Before v0.12.0, `calls` counted the runs of an observer only. The count of each system stayed 0.
A host could not tell how often a system ran, nor the cost of one run.

The Unreal host also saw about 3 us at the start of the first phase of a frame with no work.
Any host that profiles a world of Bridge meets both.
A solution counts each run of a system, and finds what the 3 us are.

## 1. The problem

- A system can run more than once in a phase, with `BRIDGE_AGAIN`, or stop for good, with `BRIDGE_END`. A time with no count hides both.
- A cost for each run needs the count: the time over the runs.
- An observer counted its runs, so the two kinds of rows did not mean the same.
- The 3 us came with no work in the phase. They could be work of Bridge for nothing, or a cost outside of Bridge.

## 2. What is written

```text
docs/extern/bridge.h.md, *bridge_profile_row_t*
  "calls: How many times the system or observer ran. A system that asks to run again counts each run, and a system that ended counts no more."
docs/extern/bridge.h.md, *bridge_profile*
  "Bridge times a run only while profile is on, at the cost of two clock reads for each run."
docs/decisions/system_trace.md, *8. Conclusion*
  "A span for the barrier, as Bevy shows its apply step: In, by Explicit."
```

## 3. References

Row D4 of the research reports in `D:/Work/m42/research` gives these references, read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Unity Entities, profiling: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/profiler-modules-entities.html | A marker of the Unity Profiler for each system, and one of Burst. Profiler modules for structural changes and for memory by archetype. Journaling records each operation in a ring, and `DISABLE_ENTITIES_JOURNALING` strips it. |
| flecs, `FLECS_STATS`: https://github.com/SanderMertens/flecs/blob/master/include/flecs/addons/stats.h | Stats of the world, the pipeline and each system, with `EcsWorldMemory`. `FLECS_METRICS` makes metrics from members. `FLECS_ALERTS` raises alerts from queries. `FLECS_PERF_TRACE` gives push and pop hooks for an outside profiler. A profiler of the script IR. |
| Bevy, `trace`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/schedule/executor/multi_threaded.rs | A span of `tracing` for each system and for each apply step. `bevy_log` sends them to Tracy or to a Chrome trace. `bevy_diagnostic` gives the frame time and the count of entities. `track_location` keeps the place in the code of each spawn and change. |
| EnTT: https://github.com/skypjack/entt | No hook and no trace in its source. |
| Unreal Mass, Insights: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine | A trace channel "Mass" for archetypes, queries and chunks. The stat category `STATCAT_Advanced`. `GetResourceSizeEx`, `FArchetypeStats` and `DebugGetArchetypesStringDetails` give the memory. |
| Bridge before v0.12.0, `profile` | Two clock reads for each run of a system or observer, and the sum of the nanoseconds for each. `calls` counts observers only. No timeline, no span and no export of a trace. |

What the references teach:

- flecs counts the calls of each system in its stats. Unity and Bevy give a marker or a span for each run, from which a profiler counts.
- Each reference gives the same counts for each kind of callback.
- A trace with spans is a part apart from the sums. Bridge has it now: `docs/decisions/system_trace.md`.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: count the runs of observers only | No change. | A system has a time with no count. The rows of the two kinds mean two things. | A host cannot give a cost for each run of a system. |
| B. Count each run of a system and of an observer, while `profile` is on | One meaning for each row. A cost for each run. | An add for each run, while `profile` is on. | A host reads the runs and the time of each system. |
| C. Count each run also while `profile` is off | A count is always there. | An add for each run in each world, also with no profile. | Each world pays the count, also when no host reads it. |
| D. Leave counts to a trace | No count in Bridge. | A host with no trace has no count. | A count only for a host that traces. |

## 5. Overlap

- `schedule_dispatch.c` already reads the clock twice for each run while `profile` is on. The count goes beside the time.
- `docs/decisions/system_trace.md` gives a span for each run, for a host that traces.
- `docs/decisions/barrier_trace.md` gives a span for each step of a barrier.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Yes: one add beside two clock reads | No: an add in each world | Yes |
| Scalable | Yes | Yes | Yes | Yes |
| Future-proof | No | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes: no new field | Partly | Yes |
| Explicit | No: a 0 that means "not counted" | Yes | Yes | No |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the count does not hang on the time | Yes | Yes |
| Control | Yes | Yes: `profile` controls it | No: no setting turns it off | Yes |

## 7. Tailor

Option B is where the choices start. Each choice gives the need it serves.

| Choice | Need |
| --- | --- |
| `calls` counts each run of a system, as it counts each run of an observer. | Explicit |
| Each run of a system that runs again adds 1 to its count. A run that does not happen adds nothing. | Explicit |
| The count and the time stay 0 while `profile` is off. A pull never resets a count. | Control, Minimal |
| No field of `bridge_profile_row_t` changes. | Minimal |

The 3 us at the start of an idle phase: a probe in the storage test ran two modules and a phase with no work.
The phase took 0.1 to 0.2 us when hot. After 64 MiB of other memory work, it took 3.5 us, with a median of 7.6 us.
So the cost is cold caches after the frame of the host, and not work that Bridge does for nothing. No code changes for it.
A host that sees the same cost reads it as the first touch of the memory of the world in a frame.

The case is `bridge_profile-times-each-system-and-observer` of `tests/shared/cases/seam.toml`. It claims a count above 0 for the system, and its false variant is `bridge_profile-off-times-nothing`.

The ABI structs are the same as before, so `BRIDGE_ABI` does not change from 1.

## 8. Conclusion

Option B, with the choices of *7. Tailor*. Built by PR #122 of v0.12.0.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a count of 0 for a system that ran is wrong. |
| C | A host that must count runs with no time, and an add that costs nothing next to a run. |
| D | Never alone: a host with no trace still reads `bridge_profile`. |

The remaining parts of the references get these verdicts:

- A marker for each system, as Unity, and a span for each system and apply step, as Bevy: In: `docs/decisions/system_trace.md` and `docs/decisions/barrier_trace.md`. A marker of Burst has no part in Bridge.
- The profiler modules of Unity for structural changes and for memory: In, in the Bridge form. The barrier trace times each step that applies the changes. `bridge_usage` and `bridge_module_usage` give the memory, and `bridge_list_tables` gives the rows of each table.
- Journaling of Unity, a record of each operation in a ring: Out, by Fast. A record of each operation costs each round. A host reads the changed rows with `bridge_read_changes`, and the steps with the trace. It comes back if a host must replay each operation of a round.
- `FLECS_STATS`, stats of the world and of each system, with its memory: In: `bridge_profile`, `bridge_usage` and `bridge_module_usage`.
- `FLECS_METRICS`, metrics from the members of components: Out, by Minimal and Extensible. A host reads a column with `bridge_read_column` and makes its own metrics.
- `FLECS_ALERTS`, alerts from queries: Out, by Minimal and Extensible. A host runs `bridge_match` and raises its own alerts.
- `FLECS_PERF_TRACE`, hooks for an outside profiler: In: `bridge_set_trace` gives each step to the host.
- The profiler of the script IR of flecs: Out. Bridge has no script.
- `bevy_log` sends the spans to Tracy or to a Chrome trace: Out of Bridge, by Modular. Bridge gives each step to the host, and the host sends it to its profiler, such as Unreal Insights or Tracy.
- `bevy_diagnostic`, the frame time and the count of entities: In, in the Bridge form. The host times its frame. `bridge_usage` gives the entities used.
- `track_location` of Bevy, the place in the code of each spawn and change: Out, by Fast and Minimal. The module ABI states no place in the source: `docs/decisions/system_trace.md`, *8. Conclusion*.
- EnTT has no hook and no trace: Out. Bridge gives a profile and a trace.
- The trace channel of Mass, with archetypes, queries and chunks: Out, by Modular. Bridge sees the call into a module, and not its walk: `docs/decisions/system_trace.md`, *8. Conclusion*.
- The stat category of Mass: Out, by Modular. A category of stats is a part of the host.
- The memory reports of Mass: In: `bridge_usage` and `bridge_module_usage` give the memory, and `bridge_list_tables` gives the rows of each table.
- `profile` of Bridge, two clock reads for each run and the sum of the nanoseconds: In. That stays.
- `calls` counts observers only, the old state: Out, by Explicit. `calls` counts each run of a system too.
- No timeline, no span and no trace, the old state: Out, by Explicit: `docs/decisions/system_trace.md` and `docs/decisions/barrier_trace.md`.
