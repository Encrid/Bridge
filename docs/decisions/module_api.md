# One module API on both backends

The question: how does one source of a module build as a native library for BB-Native, and as WebAssembly for BB-Wasm?
State: proposed on 2026-12-10, for the ruling of the owner. The owner approved the change itself: one set of macros for a module on each backend.

## 0. Where it sits

Quake III Arena built one source of its game as a DLL, to debug, and as a QVM, to ship and to mod.
Bridge has the two backends for the same reason: BB-Native runs a module in the process, and BB-Wasm runs it in a sandbox.
But a module source today builds for one backend only. Each project that wants the two builds writes a layer of its own.
Bridge-Unreal is the first one: its plan writes `bridge_unreal_game.h` for this, as a workaround.
A solution gives one set of names for a module on each backend, so a module source builds for both with no change.

It matters now, since Bridge-Unreal builds that layer in its next milestones.

## 1. The problem

- A module of BB-Wasm exports `init(void)`. A module of BB-Native exports `bridge_init(const bridge_api_t *api)`, from the macro `BRIDGE_NATIVE(name)`.
- A module of BB-Wasm reaches the entries as imports, with no argument for a context. A module of BB-Native calls each entry through the table `api`.
- BB-Wasm reads a cell with `BRIDGE_GET` and writes it with `BRIDGE_SET`, through the accessors. BB-Native reads a cell through a pointer into the shared memory.
- The macros of a declaration and of a system have one name on BB-Wasm, such as `BRIDGE_COMPONENT`. On BB-Native they have the prefix `BRIDGE_NATIVE_` and take `api` first.
- The readers of spans, of observers, of entities and of the log have different names, arguments and results on the two backends.
- BB-Native finds an export by the symbol `bridge_` and its name. So a function of a module named `bridge_<x>` can be the export of a system `<x>`.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *The exports*
  "A module is code that Bridge runs through a backend. How to write a module for a backend is the business of that backend."
docs/extern/bridge_abi.h.md, *The exports*
  "Each module exports init, shutdown and reload. A load fails if one of them is missing."
docs/extern/bridge_backend.h.md, *Instances*
  "An instance is of the backend of its image. Bridge calls an instance from one thread at a time."
docs/contributing/needs.md, *The needs*
  "Modular: ... The parts meet only through stated contracts, such as components and the C ABI."
```

`architecture.md` draws each module as compiled against the SDK of its own backend.

BB-Native, the document of the header `bridge_native_api.h`, v0.8.0:
"`BRIDGE_NATIVE` declares a module's exported function, named with a `bridge_` prefix and handed the table."

BB-Wasm, the document of its source `bridge_wasm.wat`, v0.10.0:
"`$resolve` maps a coordinate to an offset in the shared memory, or it traps."

Bridge-Unreal, its design `reflection.md`, in the section Proposed changes to Bridge and its backends:

```text
"BB-Native and BB-Wasm give one set of macros for a module: the same names for the exports,
the declarations, the systems and the accessors of cells."
```

## 3. References

Each link was checked on 2026-12-10.

| Reference | How one source builds two ways | What differs under the names |
| --- | --- | --- |
| Quake III Arena, `g_syscalls.c`: https://github.com/id-Software/Quake-III-Arena/blob/master/code/game/g_syscalls.c | The game calls `trap_Printf` and the other `trap_` functions. The DLL build links `g_syscalls.c`. | `dllEntry` keeps the pointer of the engine in a static variable, and each `trap_` function calls through it. The file stops a QVM build with `#error`. |
| Quake III Arena, `g_syscalls.asm`: https://github.com/id-Software/Quake-III-Arena/blob/master/code/game/g_syscalls.asm | The QVM build assembles this file in place of `g_syscalls.c`: `game.q3asm` names `g_syscalls` with no extension. | Each `trap_` name is a negative number, a call into the engine: `equ trap_Printf -1`. |
| Quake III Arena, `vmMain` in `g_main.c`: https://github.com/id-Software/Quake-III-Arena/blob/master/code/game/g_main.c | One entry for both builds, with a command such as `GAME_INIT`. | The DLL exports it. The QVM starts at it. |
| Unreal, the modules: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules | A module states `IMPLEMENT_MODULE` once, after its includes. | The engine source gives the macro two bodies, under `IS_MONOLITHIC`: a static registration, or an exported entry of a DLL. |

What the references teach:

- The game source names each call one way. A file or a header of each build gives the body under the name.
- The native build keeps the pointer of the engine in one variable of the module. It sets the variable at the entry, one time.
- The module states its entry once, with a macro or a fixed name. The build selects what the macro becomes.
- Nothing in the source names the build, except where the source asks for it.

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The current state: two APIs, and each project writes its own layer | No change. | Each project writes and tests the same layer again. The layers drift from the backends. |
| B. One header in Bridge that names the macros, and each backend gives the bodies under them | One file states the names. | Bridge ships a header that does not compile alone. Bridge knows how each backend calls a module. A new backend changes Bridge. |
| C. A header `bridge_module.h` in each backend, with the same names and meanings | Each backend owns its bodies, as it owns its SDK now. The module includes one name and builds for either backend. | Two headers keep one contract. A test module of the same bytes in each backend holds them together. |
| D. As C, but each macro takes a context, which BB-Wasm ignores | No variable in the module. | Each function of a game that reaches Bridge takes the context and hands it on. |
| E. BB-Native calls each export with no argument, and a module asks the backend for its table | The exports of the two backends are the same. | A module links to the library of BB-Native. The backend changes, and each native module of today breaks. |
| F. One header with `#if` on the target, in Bridge or in a new project | One file. | The header knows both backends. It is a new part, or it puts the backends into Bridge. |

## 5. Overlap

- BB-Wasm already has most of the names: `BRIDGE_DECLARE`, `BRIDGE_COMPONENT`, `BRIDGE_DECLARE_TAG`, `BRIDGE_ADD_SYSTEM`, `BRIDGE_OBSERVER`, `BRIDGE_ATTACH`, `BRIDGE_GET`, `BRIDGE_SET` and `BRIDGE_LOG`.
  They take no context, so they are already the form that both backends can give.
- BB-Native already has a body for each of them, with `api` first: `BRIDGE_NATIVE_COMPONENT`, `BRIDGE_NATIVE_ADD_SYSTEM`, `bridge_native_log` and the others.
- The readers of BB-Wasm for spans, entities, observers and toggles exist under lowercase names. BB-Native has the same readers with pointers.
- `bridge_unreal_game.h` of Bridge-Unreal was to do this work. With option C, it goes.

Thus option C adds mostly names over code that exists.

## 6. The needs

| Need | A | B | C | D | E | F |
| --- | --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes | Yes: a store at each call of an export on BB-Native | Yes | Partly: a call to the backend for the table | Yes |
| Scalable | Yes | Yes | Yes | Yes | Yes | Yes |
| Future-proof | No: each project keeps a layer | Partly: Bridge changes with each backend | Yes | Yes | Partly | No |
| Modular | Partly | No: Bridge knows the backends | Yes: each SDK stays in its backend | Yes | No: a module links to a backend | No |
| Composable | No | Yes | Yes | Yes | No: the native modules of today break | Yes |
| Extensible | Partly | Partly | Yes: a native module still uses each part of BB-Native | Yes | Yes | Partly |
| Minimal | No | Partly | Yes: one include, and the names of BB-Wasm | No: a context in each function | No | Partly |
| Explicit | Yes | Yes | Yes: a module states `BRIDGE_MODULE` once | Yes | Partly | Yes |
| Portable | Yes | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes | Yes | Yes |

## 7. Tailor

Option C is the base. For each choice, the table gives the need of `docs/contributing/needs.md` behind it.

| Choice | Need |
| --- | --- |
| The header has one name in each backend: `bridge_module.h`. A source includes it, and the include path selects the backend. | Minimal, Modular |
| The names are those of BB-Wasm where they exist. Thus no wasm module of today changes, and no name becomes an alias. | Composable, Minimal |
| Each name of the API is a macro in upper case. BB-Native exports a system `<x>` as `bridge_<x>`, so a function `bridge_<x>` of the API could take the name of a system. | Explicit |
| BB-Native keeps the table of the instance in one variable of the module, as `dllEntry` of Quake III Arena does. Each export sets it when it starts. | Minimal, Fast |
| A module states `BRIDGE_MODULE` once, in one source. On BB-Native it defines the variable, so a module of more than one source has one copy. | Explicit, Portable |
| BB-Native checks each cell as BB-Wasm does, with `assert`. A source that runs clean on BB-Native in a debug build does not trap on BB-Wasm. | Explicit |
| A source tells the backend by `BRIDGE_MODULE_NATIVE` or `BRIDGE_MODULE_WASM`, for a part that only one backend has. | Extensible, Explicit |
| The macros of BB-Native that take `api` stay. A native module such as `ue` of Bridge-Unreal keeps them. | Composable, Extensible |
| One test module, `twin.c`, is the same bytes in BB-Native and in BB-Wasm, with the same claims on its log. | Future-proof |
| No entry, no export and no layout of Bridge changes. `BRIDGE_ABI` and `BACKEND_ABI` stay. | Modular, Future-proof |

### The macros

The column BB-Native tells what the macro becomes there. In it, `self` is the variable `bridge_native_self`, which `BRIDGE_MODULE` defines.
The column BB-Wasm tells the same for a wasm module. A name in the column BB-Wasm that exists now does not change.

#### The module and its exports

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_MODULE` | Stated once at file scope, in one source of the module, with a `;` after it. | Defines the variable of the table, `bridge_native_self`, with the value `nullptr`. | A `static_assert` that the build has 32-bit pointers, as the SDK of BB-Wasm needs. |
| `BRIDGE_FUNC(name)` | Starts the definition of an export `name`, which takes nothing and gives an `int`: `init`, `reload`, `shutdown`, a system or an observer. The body follows. | Exports `bridge_<name>(const bridge_api_t *api)`. It sets `self` to `api`, then runs the body, a static function. | `BRIDGE_EXPORT(name) int name(void)`. |
| `BRIDGE_MODULE_NATIVE` | Defined with no value, only by the header of BB-Native. | Defined. | Not defined. |
| `BRIDGE_MODULE_WASM` | Defined with no value, only by the header of BB-Wasm. | Not defined. | Defined. |
| `BRIDGE_NATIVE_SELF` | The table of the instance, for a call of a function of BB-Native alone. Only BB-Native has it. | `self`. | Not defined. |

#### The declarations and the systems

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_DECLARE(kind, name, T, on_unload, storage, on_destroy)` | Declares a type of the kind `kind`, and gives its slot. `name` is a string literal. `T##_desc` is the descriptor of `T`. | `BRIDGE_NATIVE_DECLARE(self, ...)` | As now. |
| `BRIDGE_COMPONENT(name, T, on_unload, storage, on_destroy)` | `BRIDGE_DECLARE` of the kind `BRIDGE_STRUCT`. | `BRIDGE_NATIVE_COMPONENT(self, ...)` | As now. |
| `BRIDGE_DECLARE_TAG(name, on_unload, storage, on_destroy)` | Declares a tag, and gives its slot. | `BRIDGE_NATIVE_DECLARE_TAG(self, ...)` | As now. |
| `BRIDGE_ADD_SYSTEM(name, phase, terms, count, changes, change_count, before, before_count)` | Registers a system, and gives its slot. `name` and `phase` are string literals. | `BRIDGE_NATIVE_ADD_SYSTEM(self, ...)` | As now. |
| `BRIDGE_OBSERVER(name, events, terms, count, changes, change_count, before, before_count)` | Registers an observer, and gives its slot. | `BRIDGE_NATIVE_OBSERVER(self, ...)` | As now. |

#### The spans and the triggers

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_SPANS(query)` | How many spans the query of a system has. | `bridge_native_get_query(self, query)->spans` | `bridge_get_span_count(query)` |
| `BRIDGE_SPAN_TABLE(query, i)` | The table of span `i` of the query. | The `uint32_t` at `bridge_native_get_span`. | `bridge_get_span_table(bridge_get_span(query, i))` |
| `BRIDGE_ROWS(table)` | The row count of a table. | Item `table` of `rows` of the header. | `acc_get_rows(table)` |
| `BRIDGE_TRIGGERS(observer)` | How many triggers the observer has at this barrier. | `count` of `bridge_native_get_list`. | `bridge_get_trigger_count(observer)` |
| `BRIDGE_TRIGGER_ID(observer, i)` | The id of trigger `i`. | `id` of item `i` of the list. | `bridge_get_trigger_id(bridge_get_trigger(observer, i))` |
| `BRIDGE_TRIGGER_EVENTS(observer, i)` | The events of trigger `i`: a mask of items of `enum bridge_event`. | `events` of item `i` of the list. | `bridge_get_trigger_events(bridge_get_trigger(observer, i))` |

#### The entities

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_SPAWN()` | Makes an entity, and gives its id. | `self->spawn(self)` | `bridge_spawn()` |
| `BRIDGE_DESTROY(id)` | Destroys an entity. | `self->destroy(self, id)` | `bridge_destroy(id)` |
| `BRIDGE_ATTACH(id, slot, value)` | Attaches a value to an entity. `value` is an lvalue. | `BRIDGE_NATIVE_ATTACH(self, ...)` | As now. |
| `BRIDGE_DETACH(id, slot)` | Detaches a component from an entity. | `self->detach(self, id, slot)` | `bridge_detach(id, slot)` |
| `BRIDGE_IS_ALIVE(id)` | True when the id is not 0 and names a live entity. | `id != 0` and `bridge_native_is_alive`. | `bridge_is_alive(id)` |
| `BRIDGE_ENTITY(table, row)` | The id of a row. | Item `row` of the block of the table. | `acc_get_entity(table, row)` |
| `BRIDGE_LOCATION(id)` | The table in the high 32 bits and the row in the low 32 bits, or all ones for a dead id. | From the entity index, as `acc_get_location` reads it. | `acc_get_location(id)` |
| `BRIDGE_LOCATION_TABLE(at)` | The table of a location. | The high 32 bits. | `bridge_get_entity_table(at)` |
| `BRIDGE_LOCATION_ROW(at)` | The row of a location. | The low 32 bits. | `bridge_get_entity_row(at)` |

#### The cells

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_GET(T, field, slot, a, b)` | Reads `field` of the cell of `slot` at `a` and `b`. `field` is a scalar: a bool, a char, an integer or a float. | `bridge_native_resolve`, then a copy of the bytes of the field. | As now. |
| `BRIDGE_SET(T, field, slot, a, b, value)` | Writes `value` into `field` of that cell. | `bridge_native_resolve` with the flag of a store, then a copy into the field. | As now. |
| `BRIDGE_HAS(slot, id)` | True when a slot of a sparse set, a direct-indexed type or a singleton holds a value for the id. | From the layout of the slot, as `acc_has` reads it. | `bridge_has(slot, id)` |
| `BRIDGE_IS_ON(slot, table, row)` | True when the bit of the row is on in a toggle. | `bridge_native_get_bits`. | `bridge_is_on(slot, table, row)` |
| `BRIDGE_SET_TOGGLE(slot, table, row, on)` | Turns the bit of the row on or off. | `bridge_native_get_bits`. | `bridge_set_toggle(slot, table, row, on)` |

`a` and `b` depend on the storage of the slot, as in BB-Wasm now:

| Storage | `a` | `b` |
| --- | --- | --- |
| `BRIDGE_TABLE` or `BRIDGE_TOGGLE` | The table | The row |
| `BRIDGE_SPARSE_SET` or `BRIDGE_DIRECT_INDEXED` | The index of the id: its low 32 bits | Not read |
| `BRIDGE_SINGLETON` | Not read | Not read |

`bridge_native_resolve` is a new function of BB-Native. It does each step of `$resolve` of BB-Wasm, in the same order.
Where `$resolve` traps, `bridge_native_resolve` fails an `assert`.

#### The log

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_LOG(level, text, a0, a1)` | Writes a log line of a string literal and two numbers. | `bridge_native_log(self, level, ...)` | As now. |

### A module source

This source builds for both backends, with no `#if`. `game.h` gives `position_t` and `marked_t` with their descriptors.
Its log lines are the same on both backends: `twin moved 1 1` and `twin heard 1 7`.

```c
#include "bridge_module.h"
#include "game.h"

BRIDGE_MODULE;

static uint32_t position;
static uint32_t marked;
static uint32_t moving;
static uint32_t hearing;

BRIDGE_FUNC(move)
{
    uint32_t s = 0;
    uint32_t table;
    uint32_t r;

    while (s < BRIDGE_SPANS(moving)) {
        table = BRIDGE_SPAN_TABLE(moving, s);
        r = 0;
        while (r < BRIDGE_ROWS(table)) {
            BRIDGE_SET(position_t, x, position, table, r,
                BRIDGE_GET(position_t, x, position, table, r) + 1.0f);
            r++;
        }
        BRIDGE_LOG(BRIDGE_LOG_INFO, "twin moved", s + 1, r);
        s++;
    }
    return (0);
}

BRIDGE_FUNC(hear)
{
    uint64_t at = BRIDGE_LOCATION(BRIDGE_TRIGGER_ID(hearing, 0));

    BRIDGE_LOG(BRIDGE_LOG_INFO, "twin heard", BRIDGE_TRIGGERS(hearing),
        BRIDGE_GET(marked_t, by, marked, BRIDGE_LOCATION_TABLE(at),
            BRIDGE_LOCATION_ROW(at)));
    return (0);
}

static void declare_all(void)
{
    bridge_term_t moved[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};
    bridge_term_t heard[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    position = BRIDGE_COMPONENT("game:Position", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    marked = BRIDGE_COMPONENT("game:Marked", marked_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    moved[0].slot = position;
    heard[0].slot = marked;
    moving = BRIDGE_ADD_SYSTEM("move", "update", moved, 1, nullptr, 0,
        nullptr, 0);
    hearing = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER, heard, 1, nullptr, 0,
        nullptr, 0);
}

BRIDGE_FUNC(init)
{
    position_t p = {};
    marked_t m = { 7 };
    uint64_t id;

    declare_all();
    id = BRIDGE_SPAWN();
    BRIDGE_ATTACH(id, position, p);
    BRIDGE_ATTACH(id, marked, m);
    return (0);
}

BRIDGE_FUNC(reload)
{
    declare_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
```

On BB-Native, `BRIDGE_FUNC(move)` becomes, in effect:

```c
static int bridge_native_run_move(void);

BRIDGE_NATIVE_EXPORT int bridge_move(const bridge_api_t *api)
{
    bridge_native_self = api;
    return (bridge_native_run_move());
}

static int bridge_native_run_move(void)
```

The variable needs no atomic. Each instance has its own copy of the library, and Bridge never calls one instance from two threads at once.

### What stays specific to each backend

| Part | BB-Native | BB-Wasm |
| --- | --- | --- |
| The settings given before `init` | `bridge_native_get_given` reads the list in place. | `bridge_copy_given` copies it. |
| `describe` | `bridge_native_describe` gives the description in place. | `bridge_copy_description` copies it. |
| `alloc` and the bytes of a text | A pointer into the shared memory. | `acc_copy_to_shared` and `acc_copy_from_shared`. |
| The scratch arena | `bridge_native_put`, `bridge_native_lend` and `bridge_native_take`. | `bridge_put`, `bridge_lend` and `bridge_take_scratch`. |
| A log line of a format | `bridge_native_say`. | None. |
| Direct pointers into a column, a block or a sparse index | `bridge_native_get_block`, `bridge_native_get_single` and the others. | None: the accessors bound each access. |
| A fault of an access | An `assert`, in a build without `NDEBUG`. Else the behavior is undefined, since BB-Native trusts its modules. | A trap. The call fails. |
| A full scratch arena in a declaration | The entry gets the offset 0. Bridge refuses it, and the call fails. | A trap. |
| A name that a function of the module cannot take | A name that starts with `native_`, since its export would collide with a name of BB-Native. | A name of the accessors or of the SDK, such as `acc_has`. |

A source reaches a part of one backend behind `#if defined(BRIDGE_MODULE_NATIVE)` or `#if defined(BRIDGE_MODULE_WASM)`.
The macros of this API work only during a call of an export that `BRIDGE_FUNC` defines, and only on the thread of that call.

### The tests

Each backend adds `twin.c` to `tests/modules`: the source above, the same bytes in the two repositories, with `game.h` that each has now.
Each backend runs it in its own host of tests, with the same claims on the two log lines.
Each other macro has a row for each behavior that its document tells, as `docs/contributing/tests.md` asks.
On BB-Native, a row also shows that a second source of the module reads the table that the first one set.

### The versions

| Project | Release | Change |
| --- | --- | --- |
| Bridge | None | This record. No header, no entry and no layout changes. `BRIDGE_ABI` stays 1, and `BACKEND_ABI` stays. |
| BB-Native | v0.9.0 | `bridge_module.h`, `bridge_native_resolve`, and their documents. Each macro of today stays. The backend does not change. |
| BB-Wasm | v0.11.0 | `bridge_module.h`, and its document. Each macro of today stays, with its name and its meaning. The backend and the accessors do not change. |
| Bridge-Host | None | It picks the backend by the format of the file already. |

No old macro goes, so no macro is an alias. The macros of BB-Native that take `api` are not the old form of this API.
They are the form for a module of BB-Native alone, and for code that runs outside a call of an export.

## 8. Conclusion

Proposed: option C, in the form of *7. Tailor*.

- Option A comes back if the two backends must give a different API to a module on purpose.
- Option B comes back if a third backend comes, and the two headers drift in spite of the shared test module.
- Option D returns when a module calls Bridge from a thread of its own, where no export set the table.
- Option E comes back if BB-Native changes the call of an export for another reason.
- Option F comes back if one project builds both backends, and the headers then sit side by side.

### The points for the owner

| Point | Proposed | The other choice |
| --- | --- | --- |
| Where the API lives | A header `bridge_module.h` of the same name in each backend, and this record in Bridge. | One header in Bridge: option B. |
| The names | Those of BB-Wasm, and new ones in upper case. | New names on both backends, and the names of today as aliases. |
| The table on BB-Native | One variable that each export sets, and `BRIDGE_MODULE` once in the module. | A context in each macro: option D. |
| A fault on BB-Native | An `assert` at each place where BB-Wasm traps. | No check, as the macros of BB-Native today. |
| The scope | The tables above. The settings, `describe`, `alloc` and text stay specific, and come one at a time when a module needs them. | Each helper of both SDKs. |
