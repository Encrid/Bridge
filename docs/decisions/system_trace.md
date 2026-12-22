# The trace of the systems

The question: how does a host see each run of a system on its own profiler, such as Unreal Insights?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

`profile` sums the time of each system over the life of a world, and `bridge_profile` reads the sums.
A sum shows which system costs, but not when it ran, on which thread, or next to what work of the host.
A profiler of the host draws each run as a span on its timeline. It needs a begin and an end on the thread of the run.

Any host that profiles a frame meets this: Unreal Insights, Tracy, or the trace of a browser.
A solution calls the host at the begin and the end of each run, and costs nothing when the host asks for no call.

## 1. The problem

- `after_call` adds the time of a run to the sum of its system, and keeps nothing of the run itself.
- No function of the host runs on the worker thread of a system, around its call.
- A profiler wants a stable name for each kind of span, made once, and then a begin and an end for each run.

## 2. What is written

```text
docs/extern/bridge.h.md, *bridge_profile*
  "The time that each system took, summed since the world was made."
docs/contributing/needs.md, *Control*
  "A limit or a feature that costs time or memory is a setting."
docs/contributing/needs.md, *Deterministic*
  "A measure of time is no result."
```

## 3. References

The sources below on a trace of each system come from research reports read on 2026-12-10.

| Reference | What it gives a profiler |
| --- | --- |
| flecs, `FLECS_PERF_TRACE`: https://github.com/SanderMertens/flecs/blob/master/include/flecs/os_api.h | `perf_trace_push` and `perf_trace_pop` hooks in the OS API, with a name, a file and a line. Compiled out when off. |
| Bevy, the `trace` feature: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/system/function_system.rs | A `tracing` span for each run of a system, which Tracy or a Chrome trace shows. Costs nothing without the feature. |
| Unity Entities, `SystemState`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-isystem.html | One profiler marker for each system, made once, begun and ended at each update. |
| Mass Entity, the trace channel: https://dev.epicgames.com/documentation/en-us/unreal-engine/mass-entity-in-unreal-engine | Unreal Insights shows processors, queries and chunks while the channel is on. |

What the references teach:

- Each one opens a span on the thread of the run, and closes it on that thread.
- A name made once and reused per run is what Unreal Insights and Unity need for a cheap span.
- Off costs nothing in the two that compile it out, and one test in the others.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: the sums of `profile` | Nothing new. | No timeline. | Sums of time for each system, and no timeline. |
| B. A function of the host, set on the world, called at the begin and the end of each run, on the thread of the run | The host maps each call to its profiler. One test of a pointer when unset. | The host's function must bear calls from each worker at once. | A span for each run on the timeline of the profiler of the host, at one test when unset. |
| C. A flag at build time that compiles the calls in, as flecs | Nothing at all when off. | A second build of the library to profile, so a shipped game cannot turn it on. | No cost when off, and a second build to profile. |
| D. A buffer of events that the host reads after the phase | No call on the workers. | A copy for each run, memory to budget, and the spans land after the fact, off the timeline of the host. | Spans that land after the phase, off the timeline of the host. |

## 5. Overlap

- `run_system` already reads the clock around the call when `profile` is on.
- `bridge_list_systems` already names each system with its full name, which lives as long as the system.
- `bridge_set_order` already shows how a function changes the world between two phases.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Yes: one test when unset | Yes | Partly: a copy for each run |
| Scalable | Yes | Yes | Yes | Partly |
| Future-proof | No | Yes | Partly | Yes |
| Modular | Yes | Yes: Bridge knows no profiler | Yes | Yes |
| Composable | Yes | Yes | No: two builds | Yes |
| Extensible | No | Yes: any profiler | Yes | Yes |
| Minimal | Yes | Yes: one function and one struct | No | No |
| Explicit | Yes | Yes | Partly | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the calls change no result | Yes | Yes |
| Control | Partly | Yes: on and off at run time | No | Partly |

## 7. Tailor

Each choice below builds on option B and names its need.

| Choice | Need |
| --- | --- |
| `bridge_set_trace` sets the function and its `ud`, between two phases. A null function turns the trace off. | Control, Explicit |
| The function gets a `bridge_trace_t`: begin or end, the full name of the system and its length, and whether it is an observer. | Minimal |
| The name stays good until the module of the system unloads or reloads, so a host makes its span once for each name. | Fast |
| The begin comes right before Bridge enters the module, and the end right after, both on one thread. | Explicit |
| A system that does not run, being idle or not due, gets no call. | Minimal |
| The trace reads no clock. A host that wants a time reads its own. | Deterministic, Minimal |
| Calls come from each worker at once. The host's function must allow that, as the sink does not need to. | Explicit |

The module ABI keeps each struct as it is. The host gains one function and one struct, so `BRIDGE_HOST_ABI` stays 1.

| Backend | What it needs |
| --- | --- |
| BB-Native | Nothing. |
| BB-Wasm | Nothing. |
| Bridge-Host | A call of `bridge_set_trace` that opens and closes a span of Unreal Insights for each system. |

## 8. Conclusion

Option B, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: `profile` stays for its sums. |
| C | A profile that shows the test of the pointer as a cost that matters. |
| D | A host whose profiler cannot take a call from a worker thread. |

The verdicts on the other parts of the references:

- flecs gives a file and a line with each span: Out, by Minimal and Modular. A module states no place in its source for a system, and the full name finds it. It comes back if the module ABI states a source place for each system.
- Mass shows the queries and the chunks of a processor: Out, by Modular and Fast. Bridge sees the call into a module, not its walk. A module traces its walk with the profiler of its backend. A span for each chunk would cost each round. It comes back if a host must see each table that a system walks.
- A span for the barrier, as Bevy shows its apply step: In, by Explicit. The barrier runs inside the call of a phase, so a host cannot time it apart from the systems. Built by `docs/decisions/barrier_trace.md`.
- A journal of each operation, as flecs gives: Out. Such a journal writes each change in each round, a cost that each world pays. Need: Fast. It comes back if a fault cannot be found from an image of the world and the trace.
- The stats of the world and of its memory, also by table, as flecs and Mass give: In. `bridge_profile`, `bridge_usage`, `bridge_module_usage`, and `bridge_list_tables` with `describe` give them. Need: Explicit.
- The count of the entities: In, through `bridge_usage`. The time of a frame is a measure of the host. Need: Explicit.
- Metrics from fields and alerts from queries, as flecs gives: Out. A module computes them, and sends a message or a log line. Need: Modular. It comes back if many modules compute the same metric.
- A profiler of a script, as flecs gives: Out. Bridge has no script. Need: Minimal. It comes back if Bridge gets a script.
- The place in the source of each spawn and change, as Mass gives: Out, as the place of a system above. Need: Minimal. It comes back on the same condition.
- A stat category of the engine, as Mass gives: Out, a feature of the host. Need: Modular. It comes back never: the host names its own stats.
