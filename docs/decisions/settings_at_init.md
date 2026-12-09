# The settings at init

The question: how does a module read its settings in `init` and in `reload`, where it declares its types?
State: proposed on 2026-12-09, for the owner to decide.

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

What the references teach:

- Each one gives the settings before the code registers what they change. None asks the code to register first and read later.
- The settings that reach code before it runs are a plain list of keys and values. WASI gives text only; the engines give typed fields.
- A typed struct needs a layout that the code declares. Bridge has none before `init`, so a list of keys and kinds is what fits.

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The current state: settings only in the config component, after `init` | No change. | No module can declare or register from a setting. |
| B. A list of the settings in the scratch arena before `init` and `reload`, and a header field that tells where | Each setting with its kind. No entry, so no backend has to define a new one. Nothing is kept after the call. | The header grows by 8 bytes. A module reads the list itself. |
| C. B, as one text of `key=value` lines | One text, easy to show. | Each module parses text, a value loses its kind, and a text value needs an escape. |
| D. An entry `setting(at)` that finds one setting by its key or its index | Like `describe`. | BB-Native refuses an entry it does not know, so it must ship with Bridge again. Bridge keeps a copy of the settings for each module. |
| E. Bridge writes the config component before `init` | The module reads its config as it does now. | The component is declared in `init`. Bridge would need the descriptor from the host, before the module runs. |
| F. Two calls: `init` declares the config component, Bridge writes it, then a new export declares the rest | Typed. | A new export, a new step, a new timeout, and a new failure for each backend. |
| G. B, kept in a region of the private memory for the whole life of the instance | A system can read its settings too. | Memory for each module at each time. A system reads the config component already. |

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

Option B is the base. It changes in four points:

1. The list holds each setting in the order of the host. Its texts are offsets, so a module of each backend reads it in place.
2. The list lives until the first barrier of the instance. Thus `init` or `reload` reads it, and no system finds stale bytes.
3. The checks of each setting run before `init`, since Bridge copies the settings before it. A refusal then is a refusal of the config.
4. A module with `BRIDGE_NO_CONFIG` can get settings. It reads them in `init` and `reload` only, and Bridge writes no component.

### The header

`bridge_header_t` gets 2 fields at its end, so each offset that a module or a backend reads stays:

| Field | Offset | Content |
| --- | --- | --- |
| `settings` | 120 | Where the list of the settings is, in the scratch arena. 0 when the list is empty, or after the first barrier. |
| `setting_count` | 124 | How many settings the list holds. 0 after the first barrier. |

The header grows from 120 to 128 bytes. The scratch arena starts at offset 128 already, `MODULE_SCRATCH_AT` of `src/module/module.h`, so no region moves.

### The list

The list is an array of `bridge_given_t`, at a multiple of 8. The texts of the keys and of the values follow it.

```c
typedef struct {
    uint32_t key;
    uint32_t key_len;
    uint32_t kind;
    uint32_t text_len;
    union {
        uint64_t b;
        int64_t i;
        double f;
        uint32_t text;
    } v;
} bridge_given_t;
```

| Field | Content |
| --- | --- |
| `key` | Where the key is, in the private memory. |
| `key_len` | How many bytes the key has. |
| `kind` | The kind of the value: 1 to 4, as `enum bridge_setting_kind` of `include/bridge.h`. `bridge_abi.h` gets the same items as `BRIDGE_GIVEN_*`. |
| `text_len` | For a text, how many bytes it has. Else 0. |
| `v` | The value: `b` is 0 or 1, `i` an `int64_t`, `f` a `double`, and `text` where the text is. |

The size of `bridge_given_t` is 24 bytes, and its alignment 8. No text ends with a zero byte.
`scratch_used` starts past the list and its texts, so the module puts its own bytes above them.

### The rules

- Bridge writes the list before `init`, and before `reload`, from the config that the call got.
- The list holds every setting of the config, also when a config component holds them after `init`.
- A module reads the list, and does not write it. The confinement does not catch a write, and only that module reads it.
- A module that needs a setting after `init` keeps it, in its config component or in its own memory.
- The writing of the settings into the config component, at step 7 of `bridge_load`, does not change.

### The refusals

Four checks of `docs/extern/bridge.h.md`, *The settings*, move before `init`, and keep their text.
They are the checks of a setting alone: a key, a known kind, a text that is not null, and no key twice.

One reason is new:

- `its settings take <bytes> bytes, and its scratch arena has <bytes>`

With point 4, the reason of a module that has settings and no config component goes.

### The helpers of the SDKs

| Backend | Helper |
| --- | --- |
| BB-Native | `bridge_native_get_given(api, &count)` gives the list in place, and `bridge_native_find_given(api, key, key_len)` finds a setting by its key. |
| BB-Wasm | `bridge_copy_given(to, room)` copies the list and its texts into the own memory with `acc_copy_from_private`, and `bridge_find_given` finds a key in the copy. |

### Declare only if granted

The proposal: a flag of `declare` that gives 0 for a type with no grant, and does not fail the invocation.
The recommendation is against it:

- A type that the settings name and that no grant names is an error of the deployment. A refusal that names the type shows it at the load.
- The flag changes `bridge_declaration_t`, and each SDK with it, for a case that a deployment fixes in its config.
- A module that must work without a type can state it in a setting, and not declare it.

It comes back if a project shows a module whose types depend on what other modules grant at run time.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | 2 header fields, and a copy of the settings into the scratch arena when an instance starts. The checks move before `init`, and the first barrier clears the list. No allocation, and no entry. |
| BB-Native | No change of the backend. 2 helpers in the SDK. |
| BB-Wasm | No change of the backend or of the accessors. 2 helpers in the SDK. |
| Bridge-Host | No change. |

### The versions

| Project | Release | Change |
| --- | --- | --- |
| Bridge | v0.11.0 | The 2 fields of `bridge_header_t`, `bridge_given_t` and its kinds in `include/bridge_abi.h`, and the settings of a module with `BRIDGE_NO_CONFIG`. `BRIDGE_ABI` stays 1, since the seams are not complete. |
| BB-Native | v0.8.0 | The helpers, on Bridge v0.11.0. BB-Native v0.7.1 runs on Bridge v0.11.0 as it is, since no entry changes. |
| BB-Wasm | v0.10.0 | The helpers, on Bridge v0.11.0. BB-Wasm v0.9.0 runs on Bridge v0.11.0 as it is. |

## 8. Conclusion

Proposed: option B, in the form of *7. Tailor*. The owner decides it, and the two points below.

- Option C comes back if a host must hand settings that it has only as text.
- Option D comes back if a module must read a setting long after `init`, and a config component does not fit.
- Option E comes back if the host gets the layout of the config component before the load.
- Option F comes back if a module must declare from a value that Bridge computes from its config component.
- Option G comes back if systems of many modules read settings that no component holds.

### The points for the owner

| Point | Proposal | The choice that it rejects |
| --- | --- | --- |
| Whether a module with `BRIDGE_NO_CONFIG` can get settings. | Yes: it reads them in `init` and `reload` only. | No: a module with settings must name a component, and each key must be a field of it. A list of type names then needs a field of text. |
| Whether `declare` gets a flag "only if granted". | No: *Declare only if granted*. | Yes: a declare with no grant gives 0. |
