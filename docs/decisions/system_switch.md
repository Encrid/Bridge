# The switch of a system

The question: how does a tool of the host turn one system or observer off, and on again?
State: the owner approved the switch on 2026-12-12. `docs/contributing/needs.md` settles its form: *8. Conclusion*.

## 0. Where it sits

A tool of the host looks at a running world: a debugger, an inspector, or a test that isolates one behavior.
It wants to stop one system and watch what the world does without it, with no change of the module.
`docs/decisions/idle_systems.md` gives the verdict In for such a switch, by Control, and builds none.

Today a tool can only unload the whole module, which drops its other systems and its rows.
Or the module tests a singleton of its own, which needs a change of its code.
A solution gives the host one call that turns a system off and on, and one that tells its state.

## 1. The problem

- Each system of a phase runs at each call of the phase, unless its idle skip finds no row.
- A host names a system by its place in the list of `bridge_list_systems`, and has no other handle.
- `bridge_system_row_t` has no `struct_size`, so a new field changes its layout for each host.
- An off system must not change the order or the barriers of the others, or a result depends on the switch.
- A filter of `BRIDGE_CHANGED` compares the tick of a change against `seen`, the tick of the last run. An off system has no new run.
- A reload makes each system of the module anew, so a flag on the old system is lost.

## 2. What is written

```text
docs/decisions/idle_systems.md, *8. Conclusion*
  "A system that a tool turns off and on, as Unity and Mass do: In, by Control."
  "A new host function would give it; none is built."
docs/decisions/change_detection.md, *7. Tailor*
  "A reload makes the system anew, so its next run is a first run."
docs/extern/bridge.h.md, *Listing what runs*
  "A load, an unload and a reload change the list, and so each place."
docs/extern/bridge.h.md, *bridge_set_trace*
  "A system that does not run gets no call: an idle one, or an observer that heard nothing."
docs/contributing/needs.md, *Control*
  "A user changes it with no change of the code."
```

## 3. References

The references below on switching a system come from research copies read on 2026-12-12.

| Reference | What it does |
| --- | --- |
| flecs, `ecs_enable`: `research/scratch_flecs/src/entity.c:2946` | Adds or removes the tag `EcsDisabled` on the entity of the system. |
| flecs, the pipeline query: `research/scratch_flecs/src/addons/pipeline/pipeline.c:743` | A query skips each disabled system, so the pipeline and its merge points are built again without it. |
| flecs, `flecs_observer_set_disable_bit`: `research/scratch_flecs/src/observer.c:276` | A disabled observer gets no event. An event while it is off is lost. |
| Unity Entities, `SystemState.Enabled`: `research/src/unity_entities/entities/package/Unity.Entities/SystemState.cs:180` | A flag for debug tools. The system keeps its place in its group, and its update is skipped. |
| Unity Entities, `LastSystemVersion`: `research/src/unity_entities/entities/package/Unity.Entities/SystemState.cs:197` | Changes only when the system runs. So a change filter sees all that changed since its last run. |
| Bevy, `run_if` and the executor: `research/scratch/bevy/crates/bevy_ecs/src/schedule/executor/single_threaded.rs:128` | A system with a false condition is skipped in its place. Its `last_run` stays, so a filter on its next run sees each change since. |
| Unreal Mass, `UMassProcessor::MakeInactive`: `research/mass_scratch/api_API_Runtime_MassEntity_UMassProcessor_5.7.txt:277` | The processor stays in the graph and no longer runs its execute function. |
| EnTT | No scheduler of systems, so no switch: n/a. |

What the references teach:

- Unity, Bevy and Mass keep the system in its place, and skip its call. flecs alone builds its pipeline again.
- Each of them keeps the mark of the last run, so a system on again sees what changed while it was off.
- flecs alone turns an observer off. Events that come while it is off are not kept.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: no switch | No new API. | A tool unloads a module, or the module reads a singleton of its own. | Control stays in the code of each module. |
| B. The switch takes the system out of the schedule, as flecs does | An off system costs nothing. | Each switch builds the schedule again, and the levels and barriers of the others can move. | The order of a run depends on the switches before it. |
| C. The system keeps its place in the schedule, and the run skips its call, as Unity, Bevy and Mass do | One flag, tested where the idle skip is tested. The levels and barriers stay. | An off system still holds its level and its conflicts. | A tool turns a system off between two phases, and the others run as before. |
| D. A setting of the module that its system reads, as a run condition | No new host API. | Each module needs the code. `docs/decisions/idle_systems.md` gives run conditions Out. | Only systems that a module prepared can stop. |

## 5. Overlap

- The idle skip of `schedule_is_due` already skips the call of a system and keeps its place: `docs/decisions/idle_systems.md`.
- `parked` of a system takes it out of the build while its module reloads. It changes the schedule, so it is no switch.
- `bridge_system_terms` and `bridge_system_after` already name a system by its place in the list.
- No other part turns one system off.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | No: a build for each switch | Yes: one test of a flag for each due system | Yes |
| Scalable | Yes | No: a build grows with each system | Yes | Yes |
| Future-proof | No | Partly | Yes | No: each module adds its own |
| Modular | Yes | Yes | Yes | No: the host must know the setting of each module |
| Composable | No: an unload drops other systems | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | No: a rebuild path for a debug switch | Yes: two functions and one flag | No: a setting in each module |
| Explicit | Yes | Partly: levels move with no call that names them | Yes | Partly |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | No: the order depends on the switches before | Yes | Yes |
| Control | No | Yes | Yes | Partly |

## 7. Tailor

Option C is the base. Each choice below gives the need that decides it.

| Choice | Need |
| --- | --- |
| `int bridge_set_system(bridge_world_t *w, uint32_t system, bool on)` sets the switch. `system` is the place in the list of `bridge_list_systems`, as for `bridge_system_terms`. | Minimal, Fast |
| The full name "ns:mod:sys" is no form of the call. A tool reads the places from the list, and a name costs a scan and a compare. | Minimal, Fast |
| `int bridge_system_on(bridge_world_t *w, uint32_t system)` tells the switch: 1 on, 0 off, -1 for a place past the list. No field of `bridge_system_row_t` changes, since it has no `struct_size`. | Explicit, Future-proof |
| The schedule keeps an off system: its level, its order with the others, and its check of conflicts. So a system on again never meets a conflict that its load did not check. | Deterministic, Explicit |
| An off exclusive system keeps the barriers before it and after it. The others see the same barriers as when it is on. | Deterministic |
| Only a run sets `seen`, so an off system keeps the tick of its last run. On again, each change made while it was off has `now - number < now - seen`. So its filter of `BRIDGE_CHANGED` sees each such change, once. | Explicit |
| An off spell of 2147483648 ticks or more makes the next run a first run, which matches each table: `docs/decisions/change_detection.md`, *7. Tailor*. | Explicit |
| An off observer hears no event. An event while it is off is lost, as in flecs. A queue for it would grow with no bound. | Minimal, Explicit |
| An off system gets no call of the trace. Its calls and its time in `bridge_profile` stay as they were. | Explicit |
| A reload keeps the switch by name. A system of the new module is off when the old system of its name and kind was off. A new name starts on. | Control, Composable |
| An unload drops the switch with the module. A load starts each system on. | Minimal |
| A place past the list is refused with a record of the place and of the length of the list. The result is 1, and nothing changes. | Explicit |
| From the sink, or from another thread during a call, the result is 1 with no record, as for `bridge_set_order`. A module pinned to another thread refuses it with a record. | Deterministic |
| A world that stopped takes the switch, since the switch changes no row. | Control |
| The switch is state of the world, so an image and a delta hold it: `docs/decisions/net_blocks.md`, *7. Tailor*. A host that switches and must send that tick sends a full image. | Deterministic |
| The switch takes effect at the next call of a phase. A host calls it between two phases, as `bridge_set_order`. | Deterministic |

No field of a struct changes. Two functions join the seam of the host, which is still open. So `BRIDGE_HOST_ABI` keeps 1: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: Control asks for a switch with no change of the code. |
| B | A profile that shows the cost of off systems in a phase, for example thousands of them that hold levels. |
| D | A module that must decide by itself when it runs, which `docs/decisions/idle_systems.md` gives Out. |

Three more behaviors that the references give, with a verdict for each:

- `OneShot` of Mass, a processor that runs one time: In. A tool turns the system off after one phase. Need: Control.
- The gate of a processor by the net mode or the world mode, as Mass gives: Out. A deployment loads the modules of its role. Need: Modular. It comes back if one module must run in two roles with different systems.
- The processes of EnTT, which succeed, fail, abort, and run in chains: Out. A module keeps the state of its process in a component. Need: Minimal. It comes back if many modules repeat the same chains.
