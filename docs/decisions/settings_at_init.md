# The settings at init

The question: how does a module read its settings in `init` and in `reload`, where it declares its types?
State: decided on 2026-12-09. The owner chose option B, in the form of *7. Tailor*, and ruled on three points: *8. Conclusion*.

## 0. Where it sits

A module declares its types only in `init` and in `reload`. Its settings reach it only after `init`, in its config component.
Thus no module can make what it declares depend on what the deployment states.
Many modules of a project need that:

- a loader of data files, a saved game or a command console that declares the types that its settings name,
- a module with a count of slots, of layers or of channels that the deployment sets,
- a module with a feature that the deployment turns on or off, and the types and the systems of that feature.

Any project on Bridge meets this. In Mark42, the loader of data assets is the first to need it: it declares the types that its settings list.
A solution gives each module its settings before `init` and before `reload`, on each backend.
It matters now: it changes the module seam, which BB-Native and BB-Wasm follow.

## 1. The problem

- `bridge_load` calls `init` at step 4, and writes the settings into the config component at step 7. The barrier of step 8 follows.
- `bridge_reload` gives a new instance its new config, but writes no setting, and the new private memory gets its capability table only at the barrier.
- Thus in `init` and in `reload`, a module reads neither its config component nor any other component.
- `declare`, `add_system` and `observe` work only in `init` and in `reload`. Thus a module cannot declare or register from its settings.
- Bridge keeps no copy of the config after the call that got it. A module cannot ask for it later.
- A module with settings needs a config component, and each key needs a field of that struct. A list of type names fits no field well.
- A setting is a bool, an integer, a float or a text. A list of names is then one text, and each module splits it its own way.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge.h.md, *The settings of a module*
  "After init, Bridge writes each setting into the field that its key names. A field that no setting names is zero."
docs/extern/bridge.h.md, *The settings of a module*
  "A reload does not write the settings again."
docs/extern/bridge.h.md, *bridge_module_config_t*
  "Bridge reads a module config, and what it points to, only during the call of bridge_load or bridge_reload that gets it."
docs/extern/bridge.h.md, *The settings*
  "it is handed <count> settings, and states that it has no config component"
docs/extern/bridge_abi.h.md, *A declaration*
  "declare is called outside init also tells a call outside reload."
docs/extern/bridge_abi.h.md, *bridge_header_t*
  "Bridge writes it. The module writes only scratch_used and ring_head."
docs/extern/bridge_abi.h.md, *The scratch arena*
  "Each barrier sets scratch_used to 0. Thus an offset into the scratch arena is good until the end of the phase."
docs/extern/bridge_abi.h.md, *The layouts*
  "The header tells how to find data, and never what data there is: it holds no component and no field of a component."
```

## 3. References

Each link was checked on 2026-12-09. The WASI interfaces were read in full; the other rows give what their documents state.

| Reference | When the settings reach the code | Shape | Typed |
| --- | --- | --- | --- |
| WASI, `wasi:cli/environment`: https://github.com/WebAssembly/wasi-cli/blob/main/wit/environment.wit | Before and during `main`, with `get-environment` and `get-arguments` | A list of pairs of texts | No: each value is a text |
| WASI, `wasi:config/store`: https://github.com/WebAssembly/wasi-runtime-config | At each call of `get` or `get-all` | A value by its key, or each pair | No: each value is a text |
| Unity 6, `MonoBehaviour.Awake`: https://docs.unity3d.com/ScriptReference/MonoBehaviour.Awake.html | The serialized fields are set before `Awake` | The fields of the script | Yes |
| Unreal, the configuration files: https://dev.epicgames.com/documentation/en-us/unreal-engine/configuration-files-in-unreal-engine | `UPROPERTY(Config)` is read when the object is made, before its use | The fields of the class | Yes |
| flecs, the manual: https://www.flecs.dev/flecs/md_docs_2Manual.html | A module is a function: it gets its values from the code that imports it | Arguments of C | Yes |
| TOML 1.0, the arrays: https://toml.io/en/v1.0.0#array | When the file is read | An array of values, which can mix their types | Yes, for each value |

What the references teach:

- Each one gives the settings before the code registers what they change. None asks the code to register first and read later.
- The settings that reach code before it runs are a plain list of keys and values. WASI gives text only; the engines give typed fields.
- A typed struct needs a layout that the code declares. Bridge has none before `init`, so a list of keys and kinds is what fits.
- A deployment file has arrays. TOML lets one array mix its types, so a host states the kind of each item.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: settings only in the config component, after `init` | No change. | No module can declare or register from a setting. | Modules that cannot declare or register from a setting. |
| B. A list of the settings in the scratch arena before `init` and `reload`, and a header field that tells where | Each setting with its kind. No entry, so no backend has to define a new one. Nothing is kept after the call. | The header grows by 8 bytes. A module reads the list itself. | Typed settings at `init` and `reload`, and a header 8 bytes larger. |
| C. B, as one text of `key=value` lines | One text, easy to show. | Each module parses text, a value loses its kind, and a text value needs an escape. | Settings as text, which each module parses and escapes. |
| D. An entry `setting(at)` that finds one setting by its key or its index | Like `describe`. | BB-Native refuses an entry it does not know, so it must ship with Bridge again. Bridge keeps a copy of the settings for each module. | Settings found one at a time, and a BB-Native that must ship with Bridge again. |
| E. Bridge writes the config component before `init` | The module reads its config as it does now. | The component is declared in `init`. Bridge would need the descriptor from the host, before the module runs. | The config component written before `init`, from a descriptor the host must give first. |
| F. Two calls: `init` declares the config component, Bridge writes it, then a new export declares the rest | Typed. | A new export, a new step, a new timeout, and a new failure for each backend. | A typed config before the rest, at the cost of a new export and step in each backend. |
| G. B, kept in a region of the private memory for the whole life of the instance | A system can read its settings too. | Memory for each module at each time. A system reads the config component already. | Settings that each system can read, kept in memory for the whole instance. |

## 5. Overlap

- `config_check_settings` already checks each setting: a key, a kind, a text that is not null, and no key twice. It runs after `init` now.
- Bridge already writes the header of a new instance before `init`, and the scratch arena is free then.
- `describe` already writes data into the scratch arena with offsets into the private memory: `docs/extern/bridge_abi.h.md`, *describe*.
- BB-Wasm already has `acc_copy_from_private`, so a wasm module can copy the list into its own memory.

Thus option B adds no new mechanism: a header field, a copy, and a check that runs earlier.

## 6. The needs

| Need | A | B | C | D | E | F | G |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes: one copy at the start of an instance | Yes | Yes | Yes | Partly: a second call | Yes |
| Scalable | Yes | Yes: bounded by the scratch arena | Yes | Yes | Yes | Yes | Partly: memory for each module |
| Future-proof | No | Yes | Partly: kinds lost | Yes | No | Partly | Yes |
| Modular | Yes | Yes: no backend change for the core | Yes | No: each backend ships again | No: the host states a layout | No | Yes |
| Composable | No | Yes | Yes | Yes | No | Yes | Yes |
| Extensible | No | Yes: a helper of an SDK can find a key | Partly | Yes | No | Partly | Yes |
| Minimal | Yes | Yes: 2 header fields | Yes | Partly: an entry | No | No | Partly |
| Explicit | Yes | Yes: the kind of each value | No | Yes | Yes | Yes | Yes |
| Portable | Yes | Yes: offsets only | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the order of the host | Yes | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes | Partly | Yes | No: memory with no setting |

## 7. Tailor

Option B is the base. Each choice below names the need of `docs/contributing/needs.md` that it serves.

| Choice | Need |
| --- | --- |
| The list holds each setting in the order of the host, with the kind of each value. | Deterministic, Explicit |
| The texts are offsets into the private memory, so a module of each backend reads the list in place. | Portable, Fast |
| The first barrier of the instance ends the list. Thus `init` or `reload` reads it, and no system finds stale bytes. | Minimal, Explicit |
| The checks of each setting run before the module exists. A refusal then costs no instance and stops nothing. | Fast, Explicit |
| A module with `BRIDGE_NO_CONFIG` gets its settings, for `init` and `reload`. | Extensible, Control, Minimal |
| A setting can be a list of one scalar kind. | Explicit, Minimal, Extensible |
| No entry and no backend change. | Modular, Composable, Future-proof |

### The header

`bridge_header_t` gets 2 fields at its end, so each offset that a module or a backend reads stays. Need: Future-proof.

| Field | Offset | Content |
| --- | --- | --- |
| `settings` | 120 | Where the list of the settings is, in the scratch arena. 0 when the list is empty, or after the first barrier. |
| `setting_count` | 124 | How many settings the list holds. 0 after the first barrier. |

The header grows from 120 to 128 bytes. The scratch arena starts at offset 128 already, `MODULE_SCRATCH_AT` of `src/module/module.h`, so no region moves. Need: Minimal.

### The list kind

A setting of today is a bool, an integer, a float or a text. A list of type names is then one text that each module splits by its own rule.
That fails Explicit, since the items have no stated kind. It fails Minimal, since each module parses again. It forces one way to build.
Thus `bridge_setting_t` gets a fifth kind, `BRIDGE_LIST`: a list of values of one scalar kind.

```c
enum bridge_setting_kind : uint8_t {
    BRIDGE_BOOL = 1,
    BRIDGE_INT = 2,
    BRIDGE_FLOAT = 3,
    BRIDGE_STRING = 4,
    BRIDGE_LIST = 5
};

typedef struct bridge_setting_list bridge_setting_list_t;

typedef union {
    bool b;
    int64_t i;
    double f;
    const char *s;
    const bridge_setting_list_t *l;
} bridge_value_t;

struct bridge_setting_list {
    enum bridge_setting_kind item;
    uint8_t pad[3];
    uint32_t count;
    const bridge_value_t *items;
};
```

| Choice | Need |
| --- | --- |
| The list is behind `l`, so each field of `bridge_setting_t` stays. A host that fills it by position builds as it is. | Future-proof, Composable |
| `item` is `BRIDGE_BOOL` to `BRIDGE_STRING`. A list holds no list, since no field of a config component and no reader needs one. | Minimal |
| A list of 0 items can state `item` 0: it has no item to give a kind. TOML gives no kind to `[]`. | Explicit |
| `backend_setting_t` of `include/bridge_backend.h` gets the same list, since the two types are one layout. A backend refuses a list with the text it has for a wrong kind. | Modular |

Rejected: `item` and `count` in the padding of `bridge_setting_t`. It saves one pointer, but it renames the padding, and each host that fills the struct by position stops building. Bridge-Host, BB-Native and BB-Wasm all do.

The checks of a list, before the module exists:

- the kind is 1 to 5,
- `l` is not null,
- `item` is 1 to 4, or 0 for a list of 0 items,
- `items` is not null when `count` is more than 0,
- no item of a list of text is null.

The texts of the refusals are in `docs/extern/bridge.h.md`, *A module refused*.

### The list in private memory

The list is an array of `bridge_given_t` at the start of the scratch arena. The arrays of the items follow it, then the texts.

```c
enum bridge_given_kind : uint32_t {
    BRIDGE_GIVEN_BOOL = 1,
    BRIDGE_GIVEN_INT = 2,
    BRIDGE_GIVEN_FLOAT = 3,
    BRIDGE_GIVEN_TEXT = 4,
    BRIDGE_GIVEN_LIST = 5
};

typedef union {
    uint64_t b;
    int64_t i;
    double f;
    struct {
        uint32_t at;
        uint32_t len;
    } text;
    struct {
        uint32_t at;
        uint32_t count;
    } list;
} bridge_given_value_t;

typedef struct {
    uint32_t key;
    uint32_t key_len;
    enum bridge_given_kind kind;
    enum bridge_given_kind item;
    bridge_given_value_t v;
} bridge_given_t;
```

| Choice | Need |
| --- | --- |
| Each offset is into the private memory, as in `describe`. A module of each backend reads it with the tools it has. | Portable, Minimal |
| The kinds are those of `enum bridge_setting_kind`, so a host and a module count the same. `bridge_abi.h` states them again, since a module does not include `bridge.h`. | Explicit, Modular |
| An item is a `bridge_given_value_t`, of 8 bytes: one shape for a value alone and for an item. | Minimal |
| A bool fills all 8 bytes of its value, so the list has no byte that Bridge leaves undefined. | Deterministic |
| No text ends with a zero byte: each text has its length. | Minimal |
| The order of the bytes is stated, so a copy of the whole list needs no field of its length. | Deterministic, Explicit, Minimal |
| `scratch_used` starts past the list, so the module takes scratch as before. | Composable |

The layout, the order and the sizes are in `docs/extern/bridge_abi.h.md`, *The settings*.

### The rules

- Bridge writes the list before `init`, and before `reload`, from the config that the call got. Need: Explicit.
- The list holds every setting of the config, also when a config component holds them after `init`. Need: Minimal, one path.
- The confinement does not catch a write into the list, and only that module reads it. Need: Minimal.
- A module keeps a setting that it needs after `init`, in its config component or in its own memory. Need: Control.
- The header fields of the list go to 0 at the first barrier. Need: Explicit.

### A list in the config component

The ruling: a list fills a field only where the field has a matching shape. Else the load is refused with a stated reason.
A clean mapping exists: an array of the field, `T name[N]`, with `N` items. The rules:

| Field | List | Need |
| --- | --- | --- |
| An array of `N` items of a kind that a setting fills, but not of `char` | A list of `N` items. Item `i` fills item `i` of the array. | Explicit, Minimal |
| An array of `N` of `bridge_text_t` | A list of `N` texts. Bridge copies each text into the persistent share, as for one `bridge_text_t`. | Minimal |
| An array of `char` | No list: it holds one text. | Explicit |
| A field that is no array | No list. | Explicit |
| An array of another count | No list: the reason names the 2 counts. | Explicit |

| Choice | Need |
| --- | --- |
| The count must match. A shorter list would leave items of the array that mean "none" by their zero. | Explicit |
| An item reuses the check of a field of its kind. Thus a list adds no new rule of range, of enum or of bitmask. | Minimal |
| A list of any length that no field holds suits a module with `BRIDGE_NO_CONFIG`, or a module that keeps it from `init`. | Extensible, Control |

### The refusals

The four checks of a setting alone move before the module exists, and keep their text.
They check a key, a known kind, a text that is not null, and no key twice.
They become reasons of `module '<module>' is refused`, since no module exists then. Need: Explicit, Fast.

New reasons, in `docs/extern/bridge.h.md`:

- a list that is null,
- a list of an item kind that is no scalar kind,
- a list of items that is null,
- a list of text with a null item,
- settings that take more bytes than the scratch arena has,
- a list into a field that is no array, or into an array of `char`,
- a list whose count is not the count of the array.

With the ruling of `BRIDGE_NO_CONFIG`, the reason of a module that has settings and no config component goes.

### The helpers of the SDKs

| Backend | Helper | Need |
| --- | --- | --- |
| BB-Native | `bridge_native_get_given` gives the list in place. `bridge_native_find_given` finds a setting by its key, with `bridge_native_is_key`. The texts and the items are read with `bridge_native_get_private`, which `describe` brought. | Fast: no copy, Minimal |
| BB-Wasm | `bridge_copy_given` copies the list, its items and its texts into the own memory. `bridge_end_given` finds the end of the list from its stated order. `bridge_get_given_at` turns an offset of the list into an address of the copy. `bridge_find_given` and `bridge_is_given_key` find a key in the copy. | Portable: a wasm module reads only its own memory |

### Bridge-Host

Bridge-Host turns a value of its deployment file into a setting. A TOML array becomes `BRIDGE_LIST`:

| Array | Setting | Need |
| --- | --- | --- |
| Items that are all text, or all integers, or all floats, or all bools | A list of that kind. An integer and a float are two kinds, as in TOML. | Explicit |
| `[]` | A list of 0 items, with `item` 0 | Explicit |
| Items of mixed kinds, or an item that is an array or a table | A refusal of the deployment, with the rule of a setting | Explicit |

| Choice | Need |
| --- | --- |
| A module with `config=none` can take settings. The tell `MANIFEST_TOLD_NO_COMPONENT` goes. | Extensible, Control |
| The rule of a setting gets a list. Its text tells it: `text, a number, true or false, { path = "..." }, or a list of values of one kind`. | Explicit |
| A list of paths is not a list: a path is a table. | Minimal |

### Declare only if granted

The proposal was a flag of `declare` that gives 0 for a type with no grant, and does not fail the invocation. It is rejected:

- A type that the settings name and that no grant names is an error of the deployment. A refusal that names the type shows it at the load. Need: Explicit.
- The flag changes `bridge_declaration_t`, and each SDK with it, for a case that a deployment fixes in its config. Need: Minimal.
- A module that must work without a type can state it in a setting, and not declare it. Need: Control.

It comes back if a project shows a module whose types depend on what other modules grant at run time.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | 2 header fields, the list kind, and a copy of the settings into the scratch arena when an instance starts. The checks move before the module exists, and the first barrier clears the list. A list fills an array field. No entry. |
| BB-Native | No change of the backend. 3 helpers in the SDK. |
| BB-Wasm | No change of the backend or of the accessors. 5 helpers in the SDK. |
| Bridge-Host | A TOML array becomes a list setting. A module with `config=none` takes settings. It takes Bridge v0.11.0. |

### The versions

| Project | Release | Change |
| --- | --- | --- |
| Bridge | v0.11.0 | The 2 fields of `bridge_header_t`, `bridge_given_t` and its kinds, `BRIDGE_LIST` and `bridge_setting_list_t`, and the settings of a module with `BRIDGE_NO_CONFIG`. `BRIDGE_ABI` stays 1, since the seams are not complete. |
| BB-Native | v0.8.0 | The helpers, on Bridge v0.11.0. BB-Native v0.7.1 runs on Bridge v0.11.0 as it is, since no entry changes. |
| BB-Wasm | v0.10.0 | The helpers, on Bridge v0.11.0. BB-Wasm v0.9.0 runs on Bridge v0.11.0 as it is. |
| Bridge-Host | manifest-v0.3.0 | The rule of a setting takes a list, and `MANIFEST_TOLD_NO_COMPONENT` goes. |
| Bridge-Host | deployment-v0.2.0 | A module with `config=none` takes its settings, on Bridge v0.11.0. |
| Bridge-Host | host-v0.12.0 | `bridge-host` links the 2 parts, on Bridge v0.11.0. |

## 8. Conclusion

The decision is option B, in the form of *7. Tailor*, with the list kind.

- Option C comes back if a host must hand settings that it has only as text.
- Option D comes back if a module must read a setting long after `init`, and a config component does not fit.
- Option E comes back if the host gets the layout of the config component before the load.
- Option F comes back if a module must declare from a value that Bridge computes from its config component.
- Option G comes back if systems of many modules read settings that no component holds.
- A list of any length in a config component comes back if a module must keep one after `init` with no code.
  It would be a kind of field that points into the persistent share.

### The rulings of the owner

| Point | Ruling | Need | The choice that it rejects |
| --- | --- | --- | --- |
| Whether a module with `BRIDGE_NO_CONFIG` can get settings. | Yes: in `init` and in `reload`, and no component holds them. | Extensible, Control, Minimal | No: a module with settings must name a component, and each key must be a field of it. |
| Whether `declare` gets a flag "only if granted". | No: *Declare only if granted*. | Explicit, Minimal | Yes: a declare with no grant gives 0. |
| Whether a setting can be a list. | Yes: a list of one scalar kind, in `bridge_setting_t`, in `bridge_given_t`, and in an array field of its count. | Explicit, Minimal, Extensible | One text that each module splits by a rule of its own. |
