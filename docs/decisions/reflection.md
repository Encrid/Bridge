# The reflection of types

The question: how does a module find a type of the world by its name, and read what the type is?
State: proposed on 2026-12-08, for the owner to decide.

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

| Option | Pros | Cons |
| --- | --- | --- |
| A. Module queries: `find(name)` to a slot, `describe(slot)` to the declaration and the descriptor, and `types()` | Each project and each backend gets one source of truth. | A slot is of one module, and it gives a module access, so `find` cannot give a slot that the module did not declare. Three entries. |
| B. A, and a cursor: an entry for each read or write of a field by name | A module needs no layout of its own. | An entry for each field in a round. A write through Bridge is not a term, so the schedule does not see the conflict. |
| C. Host queries: a function in `include/bridge.h` | A tool of the host can show the types. | The host still cannot read a component. A loader of data that makes entities is a module, so it does not help it. |
| D. The current state: each project writes the descriptors in files at build time | No change of Bridge. | Each project does the work again. The files can differ from what runs, and a mod that loads later is not in them. |
| E. A directory of the types in the shared memory, read with loads | No call. | It takes memory of the block for each world, also with no tool. BB-Wasm needs a new accessor and check for it. Each module sees each type. |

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

### The entry

The entry comes after `alloc` in `bridge_entries_t`:

```c
uint32_t (*describe)(uint32_t at);
```

`at` is where a `bridge_lookup_t` is, in the scratch arena:

```c
typedef struct {
    uint32_t name;
    uint32_t name_len;
    uint32_t index;
    uint32_t out;
    uint32_t out_len;
} bridge_lookup_t;
```

| Field | Content |
| --- | --- |
| `name` | The offset of the name to find, in the scratch arena. |
| `name_len` | The length of the name, 1 to 127 bytes. With 0, Bridge finds the type by `index`. |
| `index` | The place of the type in the list of the world, ordered by the bytes of the names, from 0. |
| `out` | Where Bridge writes the description, in the scratch arena: a multiple of 8. |
| `out_len` | How many bytes `out` holds. |

The result is how many bytes the description has. 0 tells that no type has that name or that index.
A result above `out_len` writes nothing. The module calls again with that much room, as `module_list_imports` asks for its count.
Thus a walk of each type is a call with an index of 0, 1 and on, until a result of 0.

### The description

At `out`, Bridge writes a `bridge_description_t`. The rows of the fields, the rows of the constants and the texts follow it.
Each offset counts from the start of the private memory, and points into the room at `out`.

```c
typedef struct {
    bridge_declaration_t declaration;
    uint32_t fields;
    uint32_t field_count;
    uint32_t constants;
    uint32_t constant_count;
} bridge_description_t;

typedef struct {
    uint32_t name;
    uint32_t name_len;
    uint32_t offset;
    uint32_t count;
    enum bridge_field_kind kind;
    uint32_t type;
    uint32_t type_len;
} bridge_field_t;

typedef struct {
    int64_t value;
    uint32_t name;
    uint32_t name_len;
} bridge_constant_t;
```

| Field | Content |
| --- | --- |
| `declaration` | The declaration of the type, as its declarers state it. `name` and `desc` point into `out`. `on_unload` is 0, since each declarer states its own. |
| `fields`, `field_count` | The rows of the fields of a struct, as the descriptor orders them. A field of a struct of another type is one row, and `describe` of that type gives its fields. |
| `constants`, `constant_count` | A row for each constant of an enum or a bitmask, as the descriptor orders them. A bitmask keeps its bits in `value`. |
| `offset` | Where the field is in the type, in bytes, as Bridge laid it out. |
| `count` | The length of an array, or 0 for a field that is no array. |
| `kind` | An item of `enum bridge_field_kind`: one for each type of the type set, and `BRIDGE_FIELD_ENUM`, `BRIDGE_FIELD_BITMASK` and `BRIDGE_FIELD_STRUCT`. |
| `type`, `type_len` | For a field of a declared type, the name of that type with its namespace. 0 for each other kind. |

For a tag, `desc_len` and `field_count` are 0.
`bridge_text_t` is no declared type, thus it is no type of the list.

### The rules

- A module calls `describe` in each call: `init`, `reload`, `shutdown`, a system and an observer.
- The types change only in `bridge_load`, `bridge_unload` and `bridge_reload`, between phases. Thus each call of one phase sees one list.
- The list holds the types that the world has at the call, with the order of their names. The order does not depend on the order of the loads.
- An index can change at each call of `bridge_load`, `bridge_unload` or `bridge_reload`. A module keeps a name, not an index.
- In a reload of a list, a member sees the new declaration of a type after the member before it declared it.
- Thus a host puts a module that declares from `describe` after the declarers of those types in the list.
- A module that declares a type from `describe` is a declarer. A change of the layout then needs it in the list of the reload.
- `describe` gives a declaration and a layout, and no value. Each read and each write of a value stays with a slot, the grants and the rules.

### The grants

Each module sees each type of the world, its own and the others. A declaration is no data, and a module still needs a grant to declare the type.
The confinement does not change: `describe` writes only into the scratch arena of the module.
The other choice is to show a module only the types that a grant names. Then a generic tool needs a grant for each type, or grants of a whole namespace.

### What a module does

1. It calls `describe` with a name, or walks the indexes.
2. It reads the fields from the description, and finds each value by its offset.
3. To reach the values, it sets `on_unload`, and gives the declaration to `declare` in `init` or `reload`.
4. For a name that it meets after its `init`, the host reloads the module.

A cursor, a path such as `game:Body.at.z`, a reader of TOML or a remote protocol is a helper over the description.
Such a helper is in the SDK of a backend, or in the project, and not in Bridge.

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

`describe` refuses a call with one of these reasons. The record of the host gives it: `docs/extern/bridge_abi.h.md`, *Messages*.

- `describe: what it states lies outside the scratch arena`
- `describe: its name has <count> bytes, and a name has 1 to 127`
- `describe: its name lies outside the scratch arena`
- `describe: its room lies outside the scratch arena`
- `describe: its room is not at a multiple of 8`

## 8. Conclusion

The proposal is option A, in the form of *7. Tailor*: one entry `describe`, with the fields that Bridge laid out.

- Option B comes back as a helper of an SDK, over the description, and never as an entry of Bridge.
- Option C comes back when a tool of a host must list the types. It gives the same description, through the same code.
- Option D comes back for a tool that runs with no world, for example a check at build time.
- Option E comes back if a profile shows the calls of `describe` in a round.

### What waits

| Item | For whom |
| --- | --- |
| Whether each module sees each type, or only the types that a grant names. | The owner. |
| Whether `declare` stays in `init` and `reload` only, so that a type met later needs a reload of the module. | The owner. |
| Whether a description also tells how many modules declare the type. | The owner, when a tool asks for it. |
