# The trace of the barriers

The question: on its own profiler, how does a host tell each barrier apart from the systems around it?
State: decided on 2026-12-12, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

`bridge_set_trace` wraps every system and observer call in a begin and an end: `docs/decisions/system_trace.md`.
A barrier is Bridge's own work: it applies the queues, runs the observers, and publishes the tables.
It runs inside a call of the world, such as `bridge_run_phase` or `bridge_write`, and no module call wraps it.
So a host timeline shows a gap between two system spans, and cannot tell a barrier from its own work.

An exclusive system makes 2 more barriers in its phase, so a phase with one makes 3 in place of 1.
That cost is stated, and a host must see it to weigh it.
The record of the system trace gave this an In verdict, by Explicit, and left it unbuilt.

## 1. The problem

- A barrier runs on the thread that called the world, not on a worker.
- One call can run several barriers in a row: the observer passes.
- Observers run inside a barrier, so their spans fall inside the span of the barrier.
- `bridge_trace_t` was released in v0.15.0, with 16 bytes and 2 bytes of padding at its end.
- A host built on v0.15.0 must not break when a new kind of span comes to it.

## 2. What is written

```text
docs/decisions/system_trace.md, *8. Conclusion*
  "A span for the barrier, as Bevy shows its apply step: In, by Explicit."
docs/extern/bridge_abi.h.md, *BRIDGE_RUN_EXCLUSIVE*
  "The system runs alone, between two barriers, and each of its changes
  applies at its call."
docs/extern/bridge.h.md, *Observer passes*
  "observer_passes is the most barriers that one call of the world runs in
  a row."
```

## 3. References

The reports in `D:/Work/m42/research` cite these sources. Read on 2026-12-12, in the copies of that folder.

| Reference | What it does for the step that applies the queued changes |
| --- | --- |
| Bevy, `apply_deferred`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/schedule/executor/multi_threaded.rs | An `info_span!("apply_deferred")` around each sync point, at line 771, and in `single_threaded.rs` at line 197. One fixed name, the same macro as the span of a system. |
| flecs, `ecs_os_perf_trace_push`: https://github.com/SanderMertens/flecs/blob/master/src/commands.c | `ecs_os_perf_trace_push("flecs.commands.merge")` around the merge of the queues, with the hook that wraps each system. A fixed name with a prefix of its own. |
| Unity Entities, `EntityCommandBuffer.Playback`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entity-command-buffer-playback.html | A `ProfilerMarker` made once, `EntityCommandBuffer.cs` line 1787, begun and ended around each playback. |
| Tracy and Unreal Insights scopes: https://github.com/wolfpld/tracy and https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine | A scope opens and closes on one thread, and nests inside the scope that is open on that thread. |

What the references teach:

- Each one uses the same hook for the apply step as for a system, with a fixed name.
- None of them adds a second kind of call for it.
- The span opens on the thread that applies, and the spans of the work it triggers nest inside it.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: no span for a barrier | Nothing new. | A barrier is a gap on the timeline of the host. | The host cannot see what a barrier costs. |
| B. New values of `step`, `BRIDGE_TRACE_BARRIER_BEGIN` and `BRIDGE_TRACE_BARRIER_END` | The step names the kind. | A host built on v0.15.0 that takes each step but a begin as an end loses its pairs. | A barrier span, and a risk to the hosts of v0.15.0. |
| C. The same steps, with the fixed name `barrier`, and no new field | No change of the layout. The hosts of v0.15.0 draw a span named `barrier`. | A host tells a barrier from a system only by its name. | A barrier span, known by a name. |
| D. Option C, with a byte `barrier` taken from the padding | As C, and a host tells the kind by a field, as it tells an observer. | One byte of the padding is gone. | A barrier span, known by a stated field. |
| E. A span for each apply too, inside the call of an exclusive system | A host sees each change of an exclusive system apart. | A span for each call of a module, which is the work of the system. The other references do not span it. | More spans, inside the span of the system. |

## 5. Overlap

- `schedule_trace` already makes the `bridge_trace_t` of a system, and calls the function of the host.
- The flag `observer` already tells a host one kind of span from another.
- `barriers` of the module header already counts each barrier, so a span for each count matches it.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes: one test when unset | Yes: one test when unset | Yes: one test when unset | Partly: a test for each in-call apply |
| Scalable | Yes | Yes | Yes | Yes | Yes |
| Future-proof | No | No: it breaks some hosts of v0.15.0 | Yes | Yes: the layout and the steps stay | Yes |
| Modular | Yes | Yes | Yes | Yes | Yes |
| Composable | Yes | Partly | Yes | Yes | Yes |
| Extensible | No | Yes | Partly | Yes: other kinds can take values of the byte | Yes |
| Minimal | Yes | Yes | Yes | Yes: one byte, no new function | No |
| Explicit | No: a gap | Yes | Partly: a kind by a name | Yes: a kind by a field | Yes |
| Portable | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes | Yes |

## 7. Tailor

Each choice below builds on option D and names its need.

| Choice | Need |
| --- | --- |
| A barrier gets a begin and an end, with the same steps as a system. | Future-proof, Minimal |
| `name` is `barrier`, 7 bytes, valid while the library is loaded. It has no colon, so no system shares it. | Fast, Explicit |
| The byte at offset 14 becomes `barrier`: it is 1 on a barrier step, else 0. The byte at offset 15 stays padding. | Explicit, Future-proof |
| A barrier has one span, and each observer pass is one barrier. Thus the spans count as `barriers` of the header counts. | Explicit |
| The spans cover the barrier after a phase, the two that wrap an exclusive system, and those of `bridge_write`, load, unload and reload. | Explicit |
| The span opens before the queues apply, and closes after the barrier is counted. The observers that it runs nest inside it. | Explicit |
| The calls come on the thread that called the world. | Explicit |
| The apply at a call of an exclusive system gets no span. It is part of the run of that system, and its span covers it. | Minimal |

The size, the alignment and each offset of `bridge_trace_t` stay. `BRIDGE_HOST_ABI` stays 1, and the module ABI does not change.

| Backend | What it needs |
| --- | --- |
| BB-Native | Nothing. |
| BB-Wasm | Nothing. |
| Bridge-Host | Nothing: it calls no `bridge_set_trace`. |
| Bridge-Unreal | Nothing: its trace opens a span of Unreal Insights for each begin, named by `name`, on the thread of the call. Thus a barrier gets a span named `barrier`. |

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: the record of the system trace gave the span an In verdict. |
| B | A major version of the host ABI, which may change the steps. |
| C | Never: D keeps all that C gives. |
| E | A profile in which the apply of an exclusive system costs more than the host can find in the span of the system. |

A count of the structural changes by kind, as flecs gives: Out. The span of the barrier times the apply. Need: Minimal. It comes back if a profile shows a cost of a barrier that its span cannot explain.
