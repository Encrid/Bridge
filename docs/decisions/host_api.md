# The host API

The question: which functions does a host call between two phases to read the world, write it as a module, and list what runs?
State: decided on 2026-12-10, by `docs/contributing/needs.md`, the placement of the owner and the rulings of the project: *8. Conclusion*.

## 0. Where it sits

The tools of a project that read and write a world are a save, an inspector and the net.
The owner placed them in the host, as parts of Bridge-Host. `docs/decisions/reflection.md` rejected option C, host queries, when these tools were to be modules.
That reason is gone: this record reverses option C. A tool of the host reads through the host, and a module keeps its entries.

The host has 11 functions in `include/bridge.h`. None of them reads a type, a row or a value, or writes one.
A solution gives the host the same knowledge that a module has, and the same writes, through the same code.
It also gives a module the types that load after its `init`, so a generic module and a mod see them.

## 1. The problem

- The host reads no description of a type. Only a module calls `describe`.
- The host reads no table, column, cell or text, and no entity id.
- The host writes nothing. A save must spawn, attach and detach as a module, under its grants.
- The rule of a reload, which carries the values of a type to a new layout, runs only inside a reload.
- The host lists the modules, but not their systems, observers, terms and orders.
- A module gets a slot only from `declare`, and only in `init` and `reload`. A type that loads later has no slot for it.

## 2. What is written

```text
docs/decisions/reflection.md, *8. Conclusion*
  "Option C comes back when a tool of a host must list the types. It gives the same description, through the same code."
docs/extern/bridge.h.md, *The library*
  "Bridge calls the sink only on the thread that called a function of the world"
docs/extern/bridge_abi.h.md, *describe*
  "The list of the world holds each type of the world, in the order of the bytes of their names."
docs/extern/bridge_abi.h.md, *attach*
  "The module needs a grant to write the component, and the system that runs must state it in its changes."
```

## 3. References

The research reports in `D:/Work/m42/research` hold each reference, as read on 2026-12-10.

| Reference | What the host reads and writes |
| --- | --- |
| flecs, the REST addon and `ecs_world_to_json`: https://github.com/SanderMertens/flecs/blob/master/docs/FlecsRemoteApi.md | A tool outside the systems reads each table, column and entity, and writes through the world API. |
| Bevy, `World` and `DynamicScene`: https://docs.rs/bevy/latest/bevy/ecs/world/struct.World.html | Exclusive access between schedules reads and writes each component by its id, through reflection. |
| Unity Entities, `EntityManager`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entity-manager.html | The main thread reads and writes outside of jobs. A structural change there applies at once, and ends the safety of each job. |

What the references teach:

- Each engine gives its tools a read of each table, and a write outside the systems, at a point where no system runs.
- A write between two schedules applies at once in each of them, since nothing reads the old state.
- The tools use the reflection of the engine. Bridge has `describe`, so the host reuses it.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a tool is a module | No host function. | The owner placed the tools in the host. A module sees only its own slots, and runs only in a phase. | Tools as modules, which see only their slots, and only in a phase. |
| B. Host functions between phases, with writes that queue for the next barrier | One more path into the queue. | The write shows only after the next phase. A save cannot check what it wrote before the game runs. | Reads at any time, and writes that show only after the next phase. |
| C. Host functions between phases, with writes that apply at once through the code of a barrier | A write shows at once. The fold, the observers and the publish of a barrier do the work, so one code applies each change. | A barrier for each call of a write. A list of writes in one call keeps it to one. | Reads, and writes that show before the call returns, through the one code of a barrier. |
| D. C, with writes that change storage in place, with no fold | No barrier. | A second path for each change: the observers, the spans and the counts each need their own code. | Writes with no barrier, and a second path for each change. |

## 5. Overlap

- `abi_describe` finds a type and writes its description. It writes into the private memory of a module, so the host needs a base of its own.
- `storage_visit_values` and `storage_visit_carriers` already walk the rows and the cells of a type.
- A barrier already folds the queue of each module, runs the observers and writes the spans. A list of host writes is one more queue.
- `abi_relay` already carries a value to a new layout, field by field, by path, and names each loss.
- The schedule keeps the name, phase, terms and `before` of each system, and the order of the deployment.

Thus each function reads what Bridge keeps, or runs code that Bridge has. None lays out, folds or relays a second time.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a tool waits for a phase | Yes | Yes: a list of writes is one barrier | Yes |
| Scalable | Yes | Yes | Yes | Yes |
| Future-proof | No | Yes | Yes | Partly: each feature of storage needs a second path |
| Modular | No: the tools are in the host | Yes | Yes | Yes |
| Composable | Partly | Yes | Yes | Yes |
| Extensible | No | Yes | Yes | Yes |
| Minimal | Yes | Partly | Yes: one path for each change | No |
| Explicit | Yes | No: a write that does not show | Yes | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes: the order of the list | Partly |
| Control | Yes | Yes | Yes | Yes |

## 7. Tailor

Option C is the base. Beside each choice stands its need.

| Choice | Need |
| --- | --- |
| Each function claims the world as the others do. So it runs only between two phases, on the thread of the world, and never from a system or from the sink. | Explicit, Deterministic |
| A type is named by where it sits in the sorted list that `describe` reads. A load, an unload or a reload moves it. | Explicit |
| A read gives pointers into the shared memory, good until the next function that changes the world. Nothing is copied. | Fast, Minimal |
| A read walks in a stated order: the tables by id, the types by index, the rows in their order, and the cells by id. | Deterministic |
| A write names a loaded module. Bridge checks the grant of that module for each component at the call, as for its own attach. | Modular, Explicit |
| A write needs no `changes` of a system: no system runs between two phases, and the scheduler orders nothing there. | Explicit |
| A write takes a list of changes, and applies it in one barrier at the call: the fold, the observers and the publish. | Minimal, Fast |
| The host hands bytes to Bridge, which copies them into the arena. No pointer of the host writes the shared memory. | Explicit, Deterministic |
| A write checks each change before the first one applies, so a refusal writes nothing. | Explicit |
| The observers that a write triggers run in the barrier of that call, within `observer_passes` of the deployment. | Deterministic, Control |
| The rule of a reload is one function: old fields and old bytes in, new bytes and the losses by path out. | Minimal |
| The old fields come as descriptions that `bridge_describe` wrote. A struct inside has its own, or the layout of now. | Explicit, Deterministic |
| A relay runs the code of a reload on a stand-in module, so no second set of rules exists. | Minimal |
| The list of the systems gives the module, the name, the phase, the events, the terms and the level. `bridge_system_after` gives `before` in the module. | Explicit |
| No read gives the pairs of `bridge_set_order`, which the order of the deployment holds. The host states the pairs, so it has them. A read that gives them back adds API for no need. | Minimal, Explicit |
| A new entry `find` gives a module a slot for any type it may read, at any time. Its grants decide what it holds and writes. | Composable, Extensible |
| In a phase, `find` of a type the module does not hold asks for it, and the next barrier gives the slot. | Deterministic, Fast |
| A write sets the bit of a toggle row with a kind of its own, after the barrier of the call, and recounts the column. | Explicit |
| `bridge_spawn` refills the reserve itself when it holds fewer ids than asked. No phase runs between two calls, so no system sees it. | Explicit |
| A descriptor states the old names of a renamed field after `was`. A reload and a relay match by them, with one rule. | Future-proof, Minimal |

The ruling of the project for C3: a write takes effect before the call returns, and leaves no change that waits for a later phase.
Option C applies it at once. The queue of the module is only what the barrier at the call reads, as it reads the queue of a load.
So the observers, the counts and the spans that the next phase needs come out of the one code of a barrier, toggle counts too.
Option D rebuilds them in place, and each of them would need a second path: *6. The needs*, Minimal.

The cost is one barrier for each call of `bridge_write`, as a load or a phase pays one.
So a call takes a list of changes. A save that loads, or the net that applies a frame, pays one barrier for the list.
The room of the queue of the module bounds a list: `changes` of its config. A longer load splits into lists, with a barrier for each.

### The functions

| Function | Job |
| --- | --- |
| `bridge_describe` | C1. The description of a type by its name or its index, into a buffer of the caller, with offsets from the start of the buffer. Gives the size; 0 for no such type. |
| `bridge_count_types` | C1. The count of types in the list of the world. |
| `bridge_list_tables` | C2. Each table that has rows or is kept empty, by id: its id, its rows, its entity ids and its `kept` flag. |
| `bridge_table_types` | C2. The type indices of a table. |
| `bridge_read_column` | C2. The base, the stride and the rows of a type in a table, and its bits for a toggle. |
| `bridge_read_cells` | C2. The ids and the values of a type kept out of the tables, by id. |
| `bridge_read_value` | C2. One component of an entity named by id, copied into a buffer of the caller, with its state: `docs/decisions/read_value.md`. |
| `bridge_read_list` | C2. A list's items or a string's bytes, named by entity, type and field: `docs/decisions/list_fields.md`. |
| `bridge_read_messages` | C2. The values of one message type that the last call applied: `docs/decisions/messages.md`. |
| `bridge_read_tick` | N1. The tick of the world now: `docs/decisions/net_blocks.md`. |
| `bridge_read_changes` | N1. The types and the rows of each table that changed at or after a tick: `docs/decisions/net_blocks.md`. |
| `bridge_take_image` | N1. The image of the whole world into a buffer of the host, or its size: `docs/decisions/net_blocks.md`. |
| `bridge_take_delta` | N1. What changed since the tick of an image, into a buffer of the host, or its size: `docs/decisions/net_blocks.md`. |
| `bridge_checksum` | N1. The FNV-1a hash of the sections of the image that the world would give now: `docs/decisions/net_blocks.md`. |
| `bridge_apply_image` | N1. Puts the state of an image into the world, or refuses it with a reason: `docs/decisions/net_blocks.md`. |
| `bridge_seed_image` | N1. Gives a world that joins the storage ids of an image, before its loads: `docs/decisions/net_blocks.md`. |
| `bridge_spawn` | C3. Ids from the reserve of a module, as its `spawn` gives them. It refills the reserve first when it holds too few. |
| `bridge_alloc` | C3. Copies the bytes of a text into room of what a module reserved, its `persistent`, and gives where. |
| `bridge_write` | C3. A list of attaches, detaches, destroys, toggles and sends as a module, in one barrier. |
| `bridge_relay` | C5. Old descriptions and old bytes in; the new bytes of a type, and the losses by path, out. Changes nothing in the world. |
| `bridge_list_systems` | C7. Each system and observer, in the order of their load: module, name, phase, events and level. |
| `bridge_system_terms` | C7. The terms of a system, by type index. |
| `bridge_system_after` | C7. The systems of its module that a system states it runs after. |

### The entry

`find` is the 10th entry of `bridge_entries_t`. It takes a `bridge_lookup_t`, as `describe` does, and gives a slot or `BRIDGE_NO_SLOT`.
A slot that `find` gives reads as a slot of `declare` does. The module writes the type only with a grant.

The contract is the owner's: a module finds a type by its name at any time, in `init`, in `reload` or in a system.
A found slot holds the type as a user, so the type outlives its last declarer until each finder unloads.

The design keeps that contract safe, as structural changes already are.
A slot changes the span region, which only a barrier lays out. A slot handed out in a phase would name cells that are not there yet.
So in a phase, `find` of a type the module does not hold gives `BRIDGE_NO_SLOT`, and asks for the type.

The next barrier makes a slot of each type asked, and publishes the region again. Later calls of `find` give that slot.
A type that the module holds gives its slot at once, at any time. In `init` and `reload`, an asked type is held at once.

The asked types wait in a list of the module, as its queued changes do. Its systems run in one job, so they ask with no lock.
When two systems ask for one type, the later ask meets the earlier one, so the type gets one slot.
An asked type counts as a user from the ask, so an unload before the barrier leaves no dangling type.
Each `find` walks the slots of the module. A barrier tests one count for each module with work.

The seam is not complete, so `BRIDGE_ABI` stays 1.

### Renamed fields

A save of an old build read through a relay lost each renamed field: a loss, and a zero in the new field.
`replaces` covers a type only: the old type of a name that a reload supersedes. The fields matched by name alone.
So a struct descriptor may end with `was { field old ...; }`, and `schema_parse` keeps the old names of each field.
The match of fields is one function for a reload and a relay, so both honor them.

The rename applies to old layouts lacking a field of its new name, so one old value never fills two fields.
A descriptor whose old name is a field of now is refused, as is one old name stated by two fields.
The compiler never reads `was`, so the layout of the module stays as it was.
The old names live in the descriptor, so a module in any language states them as text.

| Option | Why not | The condition that brings it back |
| --- | --- | --- |
| A rename table in the config of a load | The rename belongs to the type, and each module that declares it would repeat it. | A deployment must rename a field of a module that it cannot change. |
| An attribute on the field, inside the braces | The body is the C struct as well, and C has no such attribute. | A descriptor that is no C struct. |
| A match by offset and type when names differ | It guesses: a field removed and one added at its place would pass as a rename. | A tool where a person confirms each rename that it guesses. |

| Backend | What it needs |
| --- | --- |
| BB-Native | The 10th entry in `enum native_entry`, its name, and `bridge_api_t`, after `describe`. |
| BB-Wasm | The import of the SDK, and the check at load that knows it. |
| Bridge-Host | Nothing: it calls the functions. |

### The size of a description

Saves hold what `bridge_describe` gave, and pass it back to `bridge_relay`. Its layout thus outlives the build that wrote it.
`struct_size` opens the declaration of each description, and it states the size of the whole description.

A relay accepts every size that some Bridge has written. A field past that size is absent, and takes its default: 0.
A size above the one of this Bridge is refused, with a record that names both sizes. A later field comes at the end, never inside.
The least is 32 bytes, through `desc_len`, since a relay needs the name, kind, size, alignment and descriptor.

`on_clone` came in v0.15.0, at the end of the description: 64 bytes. A description of 60 bytes or less has none.
A host reads it then as `BRIDGE_ON_CLONE_COPY`, since each Bridge before it copied each type but those of `BRIDGE_ON_DESTROY_KEEP`.
The refusal of an unset `on_clone` holds for a declaration alone. A declaration of another size is refused, so it never lasts.

A description of v0.12.0 states no size, so a relay of this Bridge reads none of them. No save of that version is known.

| Option | Why not | The condition that brings it back |
| --- | --- | --- |
| A number of a version in the description | It says the same as a size, and a reader needs a table that maps each number to a layout. | A field that must come inside the description, not at its end. |
| A refusal of each size but the one of now | Each save made before a new field would be lost. | A deployment that never reads a save of an older build. |
| The size of the declaration alone | The fields after the declaration could grow with no mark. | Fields after the declaration that never change. |

## 8. Conclusion

Option C, with the choices of *7. Tailor*.
The functions C4, C6, C8 and C9 come with what they show: the id ranges, each kind of term, the net, and the messages.
C6, the match of a query, came with `bridge_match`: `docs/decisions/host_query.md`.

| Option | The condition that brings it back |
| --- | --- |
| A | A tool that must run inside a phase, as a system. |
| B | A write that must wait for the next phase by design. |
| D | A profile that shows the barrier of a write as a cost that matters. |

`find` leaves the ruling of the owner on which types a module sees: `docs/decisions/reflection.md`, *The rulings of the owner*.
`describe` still gives each type to each module. `find` gives a slot only for a type of the namespace of the module or of its grants.
A slot lets the systems of the module read the cells, and the grants state each read of a module: Explicit, Modular.
It comes back if a generic module must read each type with no grant.

The verdicts on what the references give a tool beyond these functions:

- A read of one component of one entity by its id, as Bevy, flecs and EnTT give: In, by Fast. A tool reads one entity, as an inspector shows its selection. `bridge_read_value` gives it: `docs/decisions/read_value.md`.
- A type that the host registers with no module: Out, by Modular and Explicit. A type comes from the descriptor of a module, which owns its grants and its reload. A host that needs a type loads a module that declares it. It comes back if a type must exist with no module loaded.
- A write of one field by its path: Out, by Minimal. `bridge_write` attaches a whole value, so the host reads the value, changes the field, and writes it. It comes back if copies of large values show in a profile.
- A watch of changes for a tool: In, by Explicit. `bridge_read_changes` lists the types and the rows that changed at or after a tick. The case `bridge_read_changes-lists-the-rows-and-columns-a-write-changed` shows it.
- A capture of each change of a frame as a list of commands: Out, by Fast. A record of each change costs each round. `bridge_read_changes` and `bridge_take_delta` give the changes by tick. It comes back if a tool must replay each change in its order.
