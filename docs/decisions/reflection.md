# The reflection of types

The question: how does a module find a type by its name, and read what the type is?
State: decided on 2026-12-08. The owner chose option A, in the form of *7. Tailor*, and ruled on the three open points: *8. Conclusion*.

## 0. Where it sits

A module of Bridge knows a type only when it compiles the schema header of the declarer.
Many tools of a project must work with types that they do not compile:

- an editor or an inspector that shows each component of an entity,
- a loader of data that makes an entity from a table of a file, typed by the descriptor,
- a save, a load or a serializer,
- an inspector of the network, a debugger or a console,
- a tool of a mod, and content that the data drives.

Each project that uses Bridge needs this, not one project only. The first consumer is the loader of the data assets of Mark42.
A solution gives each module the names, the declarations and the layouts of the types of the world, at run time, on each backend.
The decision is relevant now, since it adds to the module seam, and BB-Native and BB-Wasm must follow it.

## 1. The problem

- No entry finds a type by its name. `declare` gives a slot only for a type that the module states byte for byte.
- No entry lists the types of the world, or gives a declaration or a descriptor that another module stated.
- The host has 11 functions in `include/bridge.h`, and none reads a type or a component.
- A module that knows a descriptor must also lay it out, as Bridge did, to find the offset of a field.
- Without help from Bridge, each project ships the descriptors again in files of its own, and they can differ from what runs.

## 2. What is written

Each quote follows the place that it comes from.

```text
docs/intern/abi/abi_declare.c.md, *The slots*
  "So there is no entry to find a type: declare does it."
docs/extern/bridge_abi.h.md, *declare*
  "Each module that declares a type states the same descriptor, the same kind, the same storage layout and the same on_destroy."
docs/extern/bridge_schema.h.md, *The macros*
  "A module that shares a component includes the schema header of the module that declares it."
docs/extern/bridge_schema.h.md, *The type set*
  "Each type of the set has one size and one alignment on each target."
docs/extern/bridge_abi.h.md, *The layouts*
  "The header tells how to find data, and never what data there is: it holds no component and no field of a component."
docs/extern/bridge_abi.h.md, *Grants*
  "Bridge checks a grant when a module declares a type, registers a system or an observer, and calls attach or detach."
docs/extern/bridge_abi.h.md, *When a type changes*
  "If another loaded module declares the type, the reload fails, and the record names the other modules."
docs/extern/bridge.h.md, *Trust and isolation*
  "The confinement bounds what a module reaches, not what it does within its reach."
docs/extern/bridge.h.md, *BRIDGE_HOST_ABI*
  "Each number of a seam of Bridge is 1 while its seam is not complete."
docs/extern/bridge_backend.h.md, *define_func*
  "Bridge defines the eight entries of the module seam, in the namespace bridge."
```

## 3. References

Each link was read on 2026-12-08.

| Reference | Find by name | List | Fields | Read or write a field by name | Costs |
| --- | --- | --- | --- | --- | --- |
| flecs v4.2.0, the addon meta: https://github.com/SanderMertens/flecs/blob/master/include/flecs/addons/meta.h | `ecs_lookup` | A query over `EcsType` | `EcsStruct` and its children of `EcsMember` | A cursor: `ecs_meta_cursor`, `ecs_meta_push`, `ecs_meta_member`, `ecs_meta_set_float`, `ecs_meta_get_float` | The type data is components on the entity of the type. `ECS_STRUCT` of `meta_c.h` parses the text of the body, as a descriptor of Bridge. |
| flecs, the remote API: https://github.com/SanderMertens/flecs/blob/master/docs/FlecsRemoteApi.md | Yes | Yes | Yes, as JSON | Yes, as JSON | A server in the process, for the explorer. |
| Bevy, `bevy_reflect` 0.20.1: https://docs.rs/bevy_reflect/latest/bevy_reflect/ | `TypeRegistry`, by type path | Yes | `TypeInfo`, `NamedField` | `Struct::field`, `GetPath::path` | A derive at compile time. A call through `dyn PartialReflect` costs a dispatch. |
| Bevy, `bevy_remote` 0.20.1: https://docs.rs/bevy_remote/latest/bevy_remote/ | `registry.schema` | `world.list_components` | `registry.schema` | `world.get_components`, `world.mutate_components` | JSON over a transport, from the registry. |
| Unity 6.3, `TypeCache`: https://docs.unity.com/en-us/engine/6000.3/script-reference/unityeditor/typecache | Through .NET | Yes | No | No | In the editor only. |
| Unity 6.3, `SerializedObject`: https://docs.unity.com/en-us/engine/6000.3/script-reference/unityeditor/serializedobject | No | `GetIterator` | Yes | `FindProperty`, then `ApplyModifiedProperties` | In the editor only. A player keeps only what the serializer keeps. |
| Unreal 4.27, `FProperty`: https://docs.unrealengine.com/4.27/en-US/API/Runtime/CoreUObject/UObject/FProperty/ | `FindObject` of a `UClass` | `TObjectIterator` | `TFieldIterator` | `FindFProperty`, `ContainerPtrToValuePtr`, `ImportText` | UHT generates the code at build time. Each class keeps its properties in memory. |
| EnTT v4.0.0, meta: https://github.com/skypjack/entt/blob/master/docs/md/meta.md | `entt::resolve` of a hashed name | `entt::resolve()` | `meta_type::data` | `meta_data::get`, `meta_data::set` | Registration at run time with `meta_factory`, in a context of its own: `meta_ctx`. |
| Godot 4.7, `ClassDB`: https://docs.godotengine.org/en/stable/classes/class_classdb.html | `class_exists` | `get_class_list` | `class_get_property_list` | `class_get_property`, `class_set_property` | A class registers at run time. A call goes through `Variant`. |

What the references teach:

- Each one gives the same four queries: find by name, list, the fields, and the value of a field by name.
- The value of a field by name is always a layer over the fields: a cursor, a path or a property. It needs no other data than the fields.
- A remote protocol, as the one of flecs or of Bevy, is a tool over the same registry. It is not in the core.
- flecs is the nearest: a type is laid out from a text in C, and the cursor is a helper over the layout.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. Module queries: `find(name)` to a slot, `describe(slot)` to the declaration and the descriptor, and `types()` | Each project and each backend gets one source of truth. | A slot is of one module, and it gives a module access, so `find` cannot give a slot that the module did not declare. Three entries. | Modules that read each type from Bridge, and a slot only for a type the module declared. |
| B. A, and a cursor: an entry for each read or write of a field by name | A module needs no layout of its own. | An entry for each field in a round. A write through Bridge is not a term, so the schedule does not see the conflict. | Modules with no layout of their own, and writes that the schedule cannot order. |
| C. Host queries: a function in `include/bridge.h` | A tool of the host can show the types. | The host still cannot read a component. A loader of data that makes entities is a module, so it does not help it. | A host tool that lists the types, and modules that still copy each layout. |
| D. The current state: each project writes the descriptors in files at build time | No change of Bridge. | Each project does the work again. The files can differ from what runs, and a mod that loads later is not in them. | Layouts that each project writes, and that can differ from what runs. |
| E. A directory of the types in the shared memory, read with loads | No call. | It takes memory of the block for each world, also with no tool. BB-Wasm needs a new accessor and check for it. Each module sees each type. | Reads with no call, at a cost in memory for each world and a new BB-Wasm check. |

## 5. Overlap

- `declare` already finds a type by its name, with a walk of the types of the world.
- Bridge already lays out each type from its descriptor, and keeps the fields and the constants of the layout.
- The settings of a module fill a field by its name: `docs/extern/bridge.h.md`, *The settings of a module*.
- `losses` already names a field by a path, for example `game:Body.at.z`: `docs/extern/bridge.h.md`, *The losses*.

Thus the work of the reflection is in Bridge already. No document gives it to a module.
A new option must give that data, and not lay out a type a second time.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Yes: a call at `init`, nothing in a round | No: a call for each field | Yes | Yes | Yes |
| Scalable | Yes | No | Yes | Yes | No: the directory grows with each type, in each world |
| Future-proof | Yes | Partly | Partly: no help for a module | No | Partly |
| Modular | Yes | Yes | Yes | Yes | Partly: a layout of the block for one feature |
| Composable | Yes: a mod that loads later is found | Yes | Yes | No | Yes |
| Extensible | Yes: a cursor or a protocol is a layer over it | Yes | Partly | No | Yes |
| Minimal | Partly: three entries | No | Partly | Yes | No |
| Explicit | Yes | Yes | Yes | No: two sources of one layout | Yes |
| Portable | Yes: offsets only | Yes | Yes | Yes | Yes |
| Deterministic | Yes, with an order by name | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes | No: memory with no setting |

## 7. Tailor

Option A is the base. It changes in three points:

1. One entry, `describe`, does the work of `find`, `describe` and `types`. A slot comes from `declare`, as it does now.
2. `describe` also gives the fields and the constants that Bridge laid out. Thus no module lays out a type a second time.
3. The declaration that `describe` writes is in the scratch arena. A module gives it to `declare` with no copy, and gets its slot.

### The contract

The contract is in `docs/extern/bridge_abi.h.md`, *describe*: the entry, the lookup, the description, the list in time and the refusals.
In short:

- 1 entry after `alloc` finds a type by its name, or by its place in a list ordered by names.
- It gives the size first, and writes only into a room big enough. Thus a module asks again with more room.
- The description holds the declaration, the rows of the fields with their offsets, and the rows of the constants.
- It gives no value. The slots and the grants still guard each value.
- Helpers such as a cursor or a path reader belong to an SDK or to the project, and not to Bridge.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | The types, ordered by their names, made again at each change of the layout of the world. A find by name is a binary search, and a find by index is one step. Each call copies the description into the scratch arena. No lock, since the list does not change in a phase, and no allocation in a round. |
| BB-Native | `define_func` refuses an entry that it does not know. Thus `enum native_entry`, its names and `bridge_api_t` get `describe`. The new pointer comes after the two bases, so a module built before keeps its offsets. A native module reads the description where it is, with no copy. |
| BB-Wasm | The library defines each entry that Bridge gives, so it needs no change for the entry. The SDK gets the import `describe`, and an accessor that copies bytes from the scratch arena to the own memory. That copy is the one cost that native does not have. The check at load learns the body of the accessor. |
| Bridge-Host | No change. |

### The versions

| Project | Release | Change |
| --- | --- | --- |
| Bridge | v0.10.0 | The entry `describe`, `bridge_lookup_t`, `bridge_description_t`, `bridge_field_t`, `bridge_constant_t` and `enum bridge_field_kind`, in `include/bridge_abi.h`. `BRIDGE_ABI` and `BACKEND_ABI` stay 1, since the seams are not complete. |
| BB-Native | v0.7.0 | The 9th entry. BB-Native v0.6.3 refuses it, so it loads no module under Bridge v0.10.0: the two releases go out together. |
| BB-Wasm | v0.9.0 | The import, the helper and the accessor of the SDK, on Bridge v0.10.0. |

### The messages

The refusals of `describe` are in `docs/extern/bridge_abi.h.md`, *A description*.

## 8. Conclusion

The decision is option A, in the form of *7. Tailor*: one entry `describe`, with the fields that Bridge laid out.

- Option B comes back as a helper of an SDK, over the description, and never as an entry of Bridge.
- Option C comes back when a tool of a host must list the types. It gives the same description, through the same code. That came: `docs/decisions/host_api.md` gives `bridge_describe` and `bridge_count_types` to the host.
- Option D comes back for a tool that runs with no world, for example a check at build time.
- Option E comes back if a profile shows the calls of `describe` in a round.

### The rulings of the owner

| Point | Ruling | The choice that it rejects |
| --- | --- | --- |
| Which types a module sees. | Each module sees each type of the world. | Only the types that a grant names: a generic tool then needs a grant for each type, or for a whole namespace. |
| When a module declares. | `declare` stays in `init` and `reload`. For a type that a module meets later, the host reloads the module. | `declare` at any time: it changes the slots of a module in a phase. |
| Whether a description counts the declarers. | No count. A description gives what a type is, and not who declares it. | A count of the declarers in `bridge_description_t`. |

The behaviors of *3. References* that the decision does not state, each with its verdict:

- A field that is a fixed array, as `ReflectKind::Array` of Bevy: In. `describe` gives `count` of the field, the length of the array. Need: Explicit.
- Text as a kind of its own: In, as `BRIDGE_FIELD_TEXT`, a list of bytes and not an opaque type. Need: Explicit.
- An opaque kind and a map kind, as flecs gives: Out. A value is bytes that each part reads, and a module keys a list or uses entities. Need: Minimal. It comes back if a type cannot be stated with the kinds of Bridge.
- The units and the ranges of the value of a field, as flecs gives: Out. Need: Minimal. It comes back if a tool of a host must show or check units.
- A reflection that a language makes, such as the enums of C++: Out. An SDK may write the descriptor from its language. Need: Modular. It comes back if a language cannot state a descriptor.
