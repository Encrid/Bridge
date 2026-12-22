# The reload of a module

The question: how does a host replace the code of a loaded module while the world runs, and what stays?
State: `bridge_reload` came first. On 2026-12-21, the audit of the references tested it against `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A developer changes the code of a module and wants to see the change in the running game, with the world as it was.
A mod can also come in a new version while a server runs.
Bridge runs each module in an instance of a backend, native or Wasm. Thus the code of a module can change, and the world stays.

A solution states what a reload replaces, what it keeps, and what it refuses.
No record states that choice today. `docs/decisions/module_api.md` gives the exports, and `docs/decisions/list_fields.md` gives the rule of a list field at a reload.

## 1. The problem

- The code of a module changes, but the rows, the entities and the settings of the world must stay.
- The types of a new instance can differ from the old ones, in their fields or in their storage.
- Two modules can declare one type, so a change of the type concerns both.
- A reload can fail at each step: the config, the start of the instance, the schedule, or the move of the rows.
- A backend may or may not run an old and a new instance side by side.

## 2. What is written

```text
docs/extern/bridge.h.md, *bridge_reload*
  "bridge_reload replaces the instances of a list of loaded modules as one, and keeps their storage."
  "The result is 0 if every new instance runs. Else the result is 1, and nothing of the list changes."
  "A list of more than one needs every module on a backend with BACKEND_SIDE_BY_SIDE."
docs/extern/bridge_abi.h.md, *When a type changes*
  "If this module alone declares the type, Bridge moves its rows to the new layout: all of them, or none."
  "A reload can also move a component to another storage layout"
docs/extern/bridge_backend.h.md, *backend_capability*
  "A reload can replace a module while the world runs."
docs/decisions/list_fields.md, *7. Tailor*
  "A reload keeps each list field that a type had, with its type of elements and its `N`."
```

## 3. References

A copy of Unreal Engine 5.9.0 and the research copies give the references below on the reload of a module. They were read on 2026-12-21.

| Reference | What it does |
| --- | --- |
| Unity Entities, `DefaultWorldInitialization.cs:43,64,87-101` | A domain reload of the code shuts each world down, and makes them again. The state of the worlds goes. |
| Unity Entities, `Documentation~/baking-overview.md:28-31,57-61`, `Unity.Entities/Diff/EntityDiffer.cs:153` | Live baking: an open subscene bakes its authored data again, and a diff patches the running world. |
| flecs, `include/flecs/addons/script.h:843-890`, `docs/FlecsScript.md:2267-2300` | No module unloads. A script and its templates reload, and an undo takes the old result back. |
| Bevy, `crates/bevy_app/src/hotpatch.rs:1-35`, `crates/bevy_ecs/src/system/function_system.rs:499-572` | The feature `hotpatching` patches the jump tables of the code of a system, and the system calls through `HotFunction`. |
| EnTT 4.0.0, `docs/md/meta.md:975-1001`, `test/CMakeLists.txt:127-172` | No reload. `meta_reset` takes a type out of the reflection, and moves no data. The libraries of its tests load through `cr`, with no claim of a reload. |
| Unreal Mass 5.9.0, `MassObserverManager.h:241`, `MassEntitySettings.h:89` | Nothing on a reload. `OnModulePackagesUnloaded` drops the observers and processors of a package that unloads. |

What the references teach:

- No reference keeps the data of the world through a change of the code and of a layout at once.
- Unity keeps nothing through a reload of the code, and patches authored data from the editor.
- Bevy patches code in place, which needs one toolchain and one process.
- flecs reloads data, scripts and templates, not code.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. No reload: unload, then load | No new API. | The rows of the types of the module go with it. | Each change of code loses the state. |
| B. A new world, as Unity does | Simple. | Each state of each module goes. | A reload of one module costs the whole world. |
| C. A patch of code in place, as Bevy does | Fast, and the data stays. | One toolchain, one process; no change of a layout. Wasm has no patch of a jump table. | Native only, and a layout change needs a restart. |
| D. The current state: a new instance of each module of a list. The storage stays, and the rows move to each new layout. | The world stays. Each backend can do it. A change of a layout moves the rows once. | A new instance per reload. A list of more than one needs side by side. | The code and the layouts change, and the world stays. |

## 5. Overlap

- `bridge_relay` gives the same match of the fields to a host, for a save: `docs/extern/bridge.h.md`, *bridge_relay*.
- The save part of Bridge-Host loads a value of an old layout through the same rule: `Bridge-Host/docs/decisions/save.md`.
- No other part replaces the code of a module.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | No: each module starts again | Yes | Yes: a move of the changed rows only |
| Scalable | Yes | No: the cost grows with the world | Yes | Yes: the cost grows with the changed types |
| Future-proof | No | No | No: one toolchain | Yes |
| Modular | Yes | No: one module stops each other | Yes | Yes |
| Composable | No: the other modules lose the rows | No | Yes | Yes |
| Extensible | Yes | Yes | Partly | Yes |
| Minimal | Yes | Yes | No: a patch tool in each backend | Yes: one function |
| Explicit | Yes | Yes | Partly: the layout cannot change | Yes: each loss is named |
| Portable | Yes | Yes | No: native only | Yes |
| Deterministic | Yes | Yes | Partly | Yes: all or nothing |
| Control | No | No | Partly | Yes: `hot_reload` and `losses` |

## 7. Tailor

Option D is the base. The need that decides each choice is in its row.

| Choice | Need |
| --- | --- |
| A reload names a list of modules, and is all or nothing. A step that fails gives 1, and leaves each module of the list as it was. | Deterministic, Explicit |
| A module reloads only with `hot_reload` of `BRIDGE_TRUE`, and on a backend with `BACKEND_RELOAD`. | Control, Explicit |
| A list of more than one needs `BACKEND_SIDE_BY_SIDE`. A single module without it reloads alone, and a failure stops it. | Portable, Explicit |
| A type that no module outside the list declares can change its layout. Bridge moves its rows once, by the names of the fields. | Future-proof |
| A type can move to another storage layout. A singleton takes one carrier at most. | Future-proof, Explicit |
| A loss of a field or of an off row of a toggle needs its name in `losses`. | Explicit |
| The settings are not written again, and the entities, the rows and the husks stay. | Composable |

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: an unload stays for a module that goes for good. |
| B | Never: a host that wants a new world destroys it and makes one. |
| C | A backend whose platform patches code in place, and a profile where a new instance costs more than a developer can wait. |

Each behavior of *3. References* follows, with its verdict and its need. An Out also gives the condition that brings it back.

- The domain reload of Unity, which makes the worlds again: Out. A reload keeps the world. Need: Future-proof. It comes back never: a host can destroy a world itself.
- Unity keeps no state of the worlds through a reload of the code: Out. Need: Composable. It comes back never.
- Live baking of Unity, a diff of authored data patched into a running world: Out. A tool of the host writes the changes with `bridge_write`. Need: Modular. It comes back if a host must patch many values in each frame, and the edits cost more than a diff.
- flecs has no unload of a module: Out, a lack. Bridge unloads and reloads. Need: Future-proof.
- The reload of scripts and templates of flecs: Out. Bridge has no script, and content is data of the host. Need: Minimal. It comes back with a script language in Bridge.
- The patch of jump tables of Bevy: Out. A new instance serves each backend, native and Wasm. Need: Portable. It comes back on the condition of C.
- EnTT has no reload, and `meta_reset` moves no data: Out. Bridge moves the rows to the new layout. Need: Future-proof.
- The libraries of the tests of EnTT, loaded through `cr`: Out, a setup of a test with no behavior. Need: Minimal.
- `OnModulePackagesUnloaded` of Mass, which drops what a package registered: In. An unload drops the systems, the observers and the types of the module: `docs/extern/bridge.h.md`, *bridge_unload*. Need: Modular.
- Mass keeps no data through a change of a layout: Out, a lack. Need: Future-proof.
