# One module API on both backends

The question: how does one source of a module build as a native library for BB-Native, and as WebAssembly for BB-Wasm?
State: decided on 2026-12-10. The owner chose option C, in the form of *7. Tailor*, and ruled on five points: *8. Conclusion*.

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

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: two APIs, and each project writes its own layer | No change. | Each project writes and tests the same layer again. The layers drift from the backends. | Two APIs, and a layer in each project that drifts from the backends. |
| B. One header in Bridge that names the macros, and each backend gives the bodies under them | One file states the names. | Bridge ships a header that does not compile alone. Bridge knows how each backend calls a module. A new backend changes Bridge. | A Bridge header that knows how each backend calls a module. |
| C. A header `bridge_module.h` in each backend, with the same names and meanings | Each backend owns its bodies, as it owns its SDK now. The module includes one name and builds for either backend. | Two headers keep one contract. A test module of the same bytes in each backend holds them together. | One set of names for a module, kept by two headers and shared test modules. |
| D. As C, but each macro takes a context, which BB-Wasm ignores | No variable in the module. | Each function of a game that reaches Bridge takes the context and hands it on. | One set of names, and a context that each game function hands on. |
| E. BB-Native calls each export with no argument, and a module asks the backend for its table | The exports of the two backends are the same. | A module links to the library of BB-Native. The backend changes, and each native module of today breaks. | The same exports, and each native module of today broken. |
| F. One header with `#if` on the target, in Bridge or in a new project | One file. | The header knows both backends. It is a new part, or it puts the backends into Bridge. | One header that knows both backends, in Bridge or in a new part. |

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
| Fast | Yes | Yes | Yes: one store in `init` and in `reload` on BB-Native | Yes | Partly: a call to the backend for the table | Yes |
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
| BB-Native keeps the table of the instance in one variable of the module, as `dllEntry` of Quake III Arena does. `init` and `reload` set it, and no other export writes it. | Minimal, Fast |
| A module states `BRIDGE_MODULE` once, in one source. On BB-Native it defines the variable, so a module of more than one source has one copy. | Explicit, Portable |
| BB-Native checks each cell as BB-Wasm does, in each build. A failed check fails the call as a trap does, and the host goes on. A source that runs clean on BB-Native does not trap on BB-Wasm. | Explicit, Deterministic |
| The settings, `describe`, `alloc` and the bytes of a text are in the API. A game module reads them, and without them each module needs `#if`. | Minimal, Composable |
| Where BB-Wasm copies, BB-Native copies too. Thus a source sees one behavior: its own copy, with offsets into the copy. | Explicit, Deterministic |
| A source tells the backend by `BRIDGE_MODULE_NATIVE` or `BRIDGE_MODULE_WASM`, for a part that only one backend has. | Extensible, Explicit |
| The macros of BB-Native that take `api` stay. A native module such as `ue` of Bridge-Unreal keeps them. | Composable, Extensible |
| The test modules `twin.c` and `twin_reach.c` are the same bytes in BB-Native and in BB-Wasm, with the same claims on their logs. | Future-proof |
| No entry, no export and no layout of Bridge changes. `BRIDGE_ABI` and `BACKEND_ABI` stay. | Modular, Future-proof |

### The table on BB-Native

The thunk of `BRIDGE_FUNC(init)` and of `BRIDGE_FUNC(reload)` sets `bridge_native_self` to the table that it gets.
The thunk of each other export writes nothing. A variable that does not hold the table that it gets fails the check `BRIDGE_NATIVE_CHECK_START`.
The preprocessor tells `init` and `reload` from the other names, so the test costs nothing at run time.

The scheduler of Bridge never runs two exports of one instance at the same time. The code shows it:

| Place | What it does |
| --- | --- |
| `src/schedule/schedule_commit.c`, lines 58 to 74 | `make_jobs` gives a module one job in a level, for its systems in that level. A module registers its systems as one run: `docs/intern/schedule/schedule_commit.c.md`, *The jobs*. |
| `src/schedule/schedule_dispatch.c`, lines 63 to 73 | `schedule_run_job` runs the systems of one job one after the other, on one thread. |
| `src/schedule/schedule_run.c`, lines 50 to 66 | `run_jobs` hands each level as one batch. The next level starts after the batch. |
| `src/schedule/schedule_run.c`, lines 35 to 48 | `schedule_run_batch` returns after `pool_run` ran each job of the batch, at line 44. |
| `src/schedule/schedule_triggered.c`, lines 9 to 24 | `hand_word` runs the batch before it hands a job of a new level. Thus observers follow the same rule. |

So one instance has at most one job in a batch, and each batch ends before the next one starts.
A store at each export would thus be no data race. The ruling of the owner keeps the store in `init` and `reload` only: one write in the life of an instance.

No export of an instance runs before its `init` or its `reload`:

| Place | What it does |
| --- | --- |
| `src/module/module_start.c`, lines 77 to 85 | `module_start` calls `init` or `reload` first, at line 82. `find_exports` finds `shutdown` and the systems only after that call gave 0. |
| `src/module/module_shutdown.c`, lines 28 to 34 | For a new instance whose first call failed, Bridge found no `shutdown`, and calls none. |

A reload makes a new instance. On BB-Native, a new instance is a new copy of the library, with its own variable: `module_compile` of BB-Native.
Thus a module that defines `init` and `reload` with `BRIDGE_FUNC` always has its table before any other export runs.
A module can still define `init` with `BRIDGE_NATIVE` and a system with `BRIDGE_FUNC`. The variable then holds `nullptr`, and the system fails that check.

### The macros

The column BB-Native tells what the macro becomes there. In it, `self` is the variable `bridge_native_self`, which `BRIDGE_MODULE` defines.
The column BB-Wasm tells the same for a wasm module. A name in the column BB-Wasm that exists now does not change.

#### The module and its exports

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_MODULE` | Stated once at file scope, in one source of the module, with a `;` after it. | Defines `bridge_native_self`, with the value `nullptr`. | A `static_assert` that the build has 32-bit pointers, as the SDK of BB-Wasm needs. |
| `BRIDGE_FUNC(name)` | Starts the definition of an export `name`, which takes nothing and gives an `int`: `init`, `reload`, `shutdown`, a system or an observer. The body follows. | Exports `bridge_<name>(const bridge_api_t *api)`, which runs the body, a static function. For `init` and `reload`, it sets `self` to `api` first. | `BRIDGE_EXPORT(name) int name(void)`. |
| `BRIDGE_MODULE_NATIVE` | Defined with no value, only by the header of BB-Native. | Defined. | Not defined. |
| `BRIDGE_MODULE_WASM` | Defined with no value, only by the header of BB-Wasm. | Not defined. | Defined. |
| `BRIDGE_NATIVE_SELF` | The table of the instance, for a call of a function of BB-Native alone. Only BB-Native has it. | `self`. | Not defined. |

#### The declarations and the systems

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_DECLARE(kind, name, T, on_unload, storage, on_destroy)` | Declares a type of the kind `kind`, and gives its slot. `name` is a string literal or an array of `char`. `T##_desc` is the descriptor of `T`. | `BRIDGE_NATIVE_DECLARE(self, ...)` | As now. |
| `BRIDGE_COMPONENT(name, T, on_unload, storage, on_destroy)` | `BRIDGE_DECLARE` of the kind `BRIDGE_STRUCT`. | `BRIDGE_NATIVE_COMPONENT(self, ...)` | As now. |
| `BRIDGE_DECLARE_TAG(name, on_unload, storage, on_destroy)` | Declares a tag, and gives its slot. | `BRIDGE_NATIVE_DECLARE_TAG(self, ...)` | As now. |
| `BRIDGE_ADD_SYSTEM(name, phase, terms, count, changes, change_count, before, before_count)` | Registers a system, and gives its slot. `name` and `phase` are string literals or arrays of `char`. | `BRIDGE_NATIVE_ADD_SYSTEM(self, ...)` | As now. |
| `BRIDGE_OBSERVER(name, events, terms, count, changes, change_count, before, before_count)` | Registers an observer, and gives its slot. | `BRIDGE_NATIVE_OBSERVER(self, ...)` | As now. |

#### The spans and the triggers

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_SPANS(query)` | How many spans the query of a system has. | `bridge_native_get_query(self, query)->spans` | `bridge_get_span_count(query)` |
| `BRIDGE_SPAN_TABLE(query, i)` | The table of span `i` of the query. | The `uint32_t` at `bridge_native_get_span`. | `bridge_get_span_table(bridge_get_span(query, i))` |
| `BRIDGE_ROWS(table)` | The row count of a table. | `bridge_native_get_table_rows(self, table)` | `acc_get_rows(table)` |
| `BRIDGE_TRIGGERS(observer)` | How many triggers the observer has at this barrier. | `count` of `bridge_native_get_list`. | `bridge_get_trigger_count(observer)` |
| `BRIDGE_TRIGGER_ID(observer, i)` | The id of trigger `i`. | `id` of `bridge_native_get_trigger(self, observer, i)` | `bridge_get_trigger_id(bridge_get_trigger(observer, i))` |
| `BRIDGE_TRIGGER_EVENTS(observer, i)` | The events of trigger `i`: a mask of items of `enum bridge_event`. | `events` of `bridge_native_get_trigger`. | `bridge_get_trigger_events(bridge_get_trigger(observer, i))` |

#### The entities

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_SPAWN()` | Makes an entity, and gives its id. | `self->spawn(self)` | `bridge_spawn()` |
| `BRIDGE_DESTROY(id)` | Destroys an entity. | `self->destroy(self, id)` | `bridge_destroy(id)` |
| `BRIDGE_ATTACH(id, slot, value)` | Attaches a value to an entity. `value` is an lvalue, of the size of the type, or the call fails. | `BRIDGE_NATIVE_ATTACH(self, ...)` | As now. |
| `BRIDGE_ATTACH_ZEROED(id, slot)` | Attaches the zero value of the slot. A tag takes only this attach. | `self->attach(self, id, slot, BRIDGE_ZEROED)` | `bridge_attach(id, slot, BRIDGE_ZEROED)` |
| `BRIDGE_DETACH(id, slot)` | Detaches a component from an entity. | `self->detach(self, id, slot)` | `bridge_detach(id, slot)` |
| `BRIDGE_IS_ALIVE(id)` | True when the id is not 0 and names a live entity. | `bridge_native_is_live(self, id)` | `bridge_is_alive(id)` |
| `BRIDGE_ENTITY(table, row)` | The id of a row. | `bridge_native_get_entity(self, table, row)` | `acc_get_entity(table, row)` |
| `BRIDGE_LOCATION(id)` | The table in the high 32 bits and the row in the low 32 bits, or all ones for a dead id. | `bridge_native_get_location(self, id)` | `acc_get_location(id)` |
| `BRIDGE_LOCATION_TABLE(at)` | The table of a location. | The high 32 bits. | `bridge_get_entity_table(at)` |
| `BRIDGE_LOCATION_ROW(at)` | The row of a location. | The low 32 bits. | `bridge_get_entity_row(at)` |

#### The cells

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_GET(T, field, slot, a, b)` | Reads `field` of the cell of `slot` at `a` and `b`. `field` is a scalar: a bool, a char, an integer or a float. | `bridge_native_resolve`, then a read of the field. | As now. |
| `BRIDGE_SET(T, field, slot, a, b, value)` | Writes `value` into `field` of that cell. | `bridge_native_resolve` with the flag of a store, then a write of the field. | As now. |
| `BRIDGE_GET_ID(T, field, slot, id)` | Reads `field` of the cell of `id`, in a sparse set, a direct-indexed type or a singleton. | `bridge_native_resolve` with the id as the cell. | `acc_get_*` with the id as the location. |
| `BRIDGE_SET_ID(T, field, slot, id, value)` | Writes `value` into `field` of the cell of `id`. | `bridge_native_resolve` with the id and the flag of a store. | `acc_set_*` with the id as the location. |
| `BRIDGE_HAS(slot, id)` | True when a live entity has the component, in each storage kind: a table, a toggle, a tag, a sparse set or a direct-indexed type. A singleton answers whether it holds a value, for any id. | `bridge_native_has(self, slot, id)` | `bridge_has(slot, id)` |
| `BRIDGE_IS_ON(slot, table, row)` | True when the bit of the row is on in a toggle. | `bridge_native_is_on(self, slot, table, row)` | `bridge_is_on(slot, table, row)` |
| `BRIDGE_SET_TOGGLE(slot, table, row, on)` | Turns the bit of the row on or off. | `bridge_native_set_toggle(self, cell, on)` | `bridge_set_toggle(slot, table, row, on)` |

The cell depends on the storage of the slot:

| Storage | Macros | The cell |
| --- | --- | --- |
| `BRIDGE_TABLE` or `BRIDGE_TOGGLE` | `BRIDGE_GET` and `BRIDGE_SET` | `a` is the table, and `b` is the row. |
| `BRIDGE_SPARSE_SET` or `BRIDGE_DIRECT_INDEXED` | `BRIDGE_GET_ID` and `BRIDGE_SET_ID` | The whole id. A stale id fails, as its generation is checked. |
| `BRIDGE_SINGLETON` | Either | Not read. |

`bridge_native_resolve` is a new function of BB-Native. It does each step of `$resolve` of BB-Wasm, in the same order.
Where `$resolve` traps, `bridge_native_resolve` fails a check. The readers of the entities, the toggles, the spans and the triggers do the same with their accessors.

A failed check calls the entry `fail` of BB-Native, which never returns. On the thread of the call, the backend jumps back into `call` with `longjmp`. Nothing runs after the check, as after a trap.
`call` then fails, with the name of the check, and Bridge fails the system. On a thread of the module, `fail` ends that thread, and the call fails when it returns.

A query, a span, an observer or a trigger past its count fails on both backends. So does an attach of a value of another size than the type.
`BRIDGE_HAS` neither traps nor fails: it gives false for a slot past the last type, a stale id and a destroyed entity.

Bridge publishes the types of a module after its `init`, so the header of the first `init` holds no type.
A cell read or write in that `init` fails the slot check on BB-Native and traps on BB-Wasm, and the load fails.
A module gives first values through `BRIDGE_ATTACH`. The twin probes 74 and 75 show it on both backends.

#### The settings given before init

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `bridge_given_copy_t` | A type, not a macro: `to` and `room`, the place of the copy, and then `at` and `count`, which the copy writes. | A type of the same name and fields. | As now. |
| `BRIDGE_COPY_GIVEN(copy)` | Copies the list of the settings into `to`, if it fits in `room`. Gives the bytes that the list takes, and 0 with no setting. | `bridge_native_copy_given(self, copy)` | `bridge_copy_given(copy)` |
| `BRIDGE_FIND_GIVEN(copy, key)` | The setting of the copy with the key `key`, a string literal, or `nullptr`. | `bridge_native_find_copied(copy, key, len)` | `bridge_find_given(copy, key, len)` |
| `BRIDGE_GIVEN_AT(copy, at)` | The place in the copy of an offset of the list: a text or the items of a list. | `bridge_native_get_copied(copy, at)` | `bridge_get_given_at(copy, at)` |

The list is there only in `init` and `reload`, as `docs/extern/bridge_abi.h.md`, *The settings*, tells.

#### describe

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `bridge_ask_t` | A type, not a macro: the name or the index to find, and the place of the copy. `out` is written by the copy. | A type of the same name and fields. | As now. |
| `BRIDGE_COPY_DESCRIPTION(ask)` | Copies the description into `to`, if it fits in `room`. Gives its size, and 0 when no type matches. | `bridge_native_copy_description(self, ask)` | `bridge_copy_description(ask)` |
| `BRIDGE_DESCRIBED_AT(ask, at)` | The place in the copy of an offset of the description. | `bridge_native_get_described(ask, at)` | `bridge_get_described(ask, at)` |

#### alloc and the bytes of a text

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_ALLOC(len)` | Takes `len` bytes of the persistent arena, and gives their offset into the shared memory. | `self->alloc(self, len)` | `bridge_alloc(len)` |
| `BRIDGE_COPY_TO_SHARED(at, from, len)` | Copies `len` bytes of the module to `at`, inside one range that the module owns. | `bridge_native_copy_to_shared(self, at, from, len)` | `acc_copy_to_shared(at, from, len)` |
| `BRIDGE_COPY_FROM_SHARED(to, at, len)` | Copies `len` bytes at `at`, inside the arena that the module can read, to the module. | `bridge_native_copy_from_shared(self, to, at, len)` | `acc_copy_from_shared(to, at, len)` |

A text of a component is a `bridge_text_t`. Its `at` and `len` are read with `BRIDGE_GET`, and its bytes with `BRIDGE_COPY_FROM_SHARED`.

#### The log

| Macro | Meaning | BB-Native | BB-Wasm |
| --- | --- | --- | --- |
| `BRIDGE_LOG(level, text, a0, a1)` | Writes a log line of a string literal and two numbers. | `bridge_native_log(self, level, ...)` | As now. |

### A module source

This source builds for both backends, with no `#if`. `twin.h` gives `position_t`, `marked_t` and `label_t`, a text, with their descriptors.
With the settings `step = 3`, `mark = 7` and `label = "hello"`, its log lines are the same on both backends: `twin moved 1 3`, `twin heard 1 7` and `twin label 5 532`.
532 is the sum of the bytes of `hello`.

```c
#include "bridge_module.h"
#include "twin.h"

BRIDGE_MODULE;

static uint32_t position;
static uint32_t marked;
static uint32_t label;
static uint32_t moving;
static uint32_t hearing;
static int64_t step = 1;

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
                BRIDGE_GET(position_t, x, position, table, r) + (float)step);
            r++;
        }
        BRIDGE_LOG(BRIDGE_LOG_INFO, "twin moved", s + 1,
            (uint32_t)BRIDGE_GET(position_t, x, position, table, 0));
        s++;
    }
    return (0);
}

static uint32_t add_bytes(const char *text, uint32_t len)
{
    uint32_t sum = 0;
    uint32_t i = 0;

    while (i < len) {
        sum += (uint8_t)text[i];
        i++;
    }
    return (sum);
}

BRIDGE_FUNC(hear)
{
    char text[32];
    uint64_t at = BRIDGE_LOCATION(BRIDGE_TRIGGER_ID(hearing, 0));
    uint32_t table = BRIDGE_LOCATION_TABLE(at);
    uint32_t row = BRIDGE_LOCATION_ROW(at);
    uint32_t len = BRIDGE_GET(label_t, text.len, label, table, row);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "twin heard", BRIDGE_TRIGGERS(hearing),
        BRIDGE_GET(marked_t, by, marked, table, row));
    if (len > sizeof(text))
        len = sizeof(text);
    BRIDGE_COPY_FROM_SHARED(text,
        BRIDGE_GET(label_t, text.at, label, table, row), len);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "twin label", len, add_bytes(text, len));
    return (0);
}

static int64_t get_int(const bridge_given_t *g, int64_t otherwise)
{
    if (!g || g->kind != BRIDGE_GIVEN_INT)
        return (otherwise);
    return (g->v.i);
}

static void declare_all(bridge_given_copy_t *c)
{
    bridge_term_t moved[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};
    bridge_term_t heard[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    position = BRIDGE_COMPONENT("game:Position", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    marked = BRIDGE_COMPONENT("game:Marked", marked_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    label = BRIDGE_COMPONENT("game:Label", label_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    moved[0].slot = position;
    heard[0].slot = marked;
    moving = BRIDGE_ADD_SYSTEM("move", "update", moved, 1, nullptr, 0,
        nullptr, 0);
    hearing = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER, heard, 1, nullptr, 0,
        nullptr, 0);
    BRIDGE_COPY_GIVEN(c);
    step = get_int(BRIDGE_FIND_GIVEN(c, "step"), 1);
}

static void attach_label(uint64_t id, const bridge_given_copy_t *c)
{
    const bridge_given_t *g = BRIDGE_FIND_GIVEN(c, "label");
    label_t l = {};

    if (!g || g->kind != BRIDGE_GIVEN_TEXT)
        return;
    l.text.len = g->v.text.len;
    l.text.at = BRIDGE_ALLOC(l.text.len);
    BRIDGE_COPY_TO_SHARED(l.text.at, BRIDGE_GIVEN_AT(c, g->v.text.at),
        l.text.len);
    BRIDGE_ATTACH(id, label, l);
}

BRIDGE_FUNC(init)
{
    uint64_t room[32];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    position_t p = {};
    marked_t m = {};
    uint64_t id;

    declare_all(&c);
    m.by = (uint32_t)get_int(BRIDGE_FIND_GIVEN(&c, "mark"), 7);
    id = BRIDGE_SPAWN();
    BRIDGE_ATTACH(id, position, p);
    BRIDGE_ATTACH(id, marked, m);
    attach_label(id, &c);
    return (0);
}

BRIDGE_FUNC(reload)
{
    uint64_t room[32];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };

    declare_all(&c);
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
```

On BB-Native, `BRIDGE_FUNC(init)` becomes, in effect, the code below. For a name other than `init` and `reload`, the argument `true` is `false`.

```c
static int bridge_native_run_init(void);

BRIDGE_NATIVE_EXPORT int bridge_init(const bridge_api_t *api)
{
    bridge_native_start(api, true);
    return (bridge_native_run_init());
}

static int bridge_native_run_init(void)
```

### What stays specific to each backend

Only four parts stay specific. Each one cannot be the same on the two backends:

| Part | BB-Native | BB-Wasm | Why it stays specific |
| --- | --- | --- | --- |
| A fault of an access | A check of the SDK, in each build. The call fails, and the module goes on. | A trap. The call fails, and the module goes on. | BB-Native runs the module in the process of the host, with no sandbox. The checks cover the API only: a wild pointer of the module still reaches the memory of the host. |
| The scratch arena | `bridge_native_put`, `bridge_native_lend` and `bridge_native_take`. A full arena gives 0. | `bridge_put`, `bridge_lend` and `bridge_take_scratch`. A full arena traps. | It is the layer under the API: each macro stages its statement there. A module that uses the API has no need of it. A full arena fails in the way of the backend. |
| `bridge_native_say` | A log line from a format, through `vsnprintf`. | None. | It needs the C library to format. A wasm module has no C library in its SDK. |
| Raw pointers | `bridge_native_get_block`, `bridge_native_get_single`, `bridge_native_get_header` and the others. | None. | A wasm module reaches the shared and the private memory only through the accessors. It cannot hold a pointer into them. |

A name of a function of the module must not collide with a name of a backend:

- On BB-Native, a name that starts with `native_`, since its export `bridge_native_<x>` is a name of BB-Native.
- On BB-Wasm, a name of the accessors or of the SDK, such as `acc_has`.

A source reaches a part of one backend behind `#if defined(BRIDGE_MODULE_NATIVE)` or `#if defined(BRIDGE_MODULE_WASM)`.
The macros of this API work only on the thread of a call of an export that `BRIDGE_FUNC` defines.

### The tests

Each backend adds `twin.c`, `twin_reach.c` and `twin.h` to `tests/modules`, the same bytes in the two repositories.
`twin.c` is the source above. `twin_reach.c` uses each other macro: the tags, the sparse sets, the toggles, the singletons, `describe`, a detach and a destroy.
Each backend runs them in its own host of tests, with the same claims on their log lines.
Each macro has a row for each behavior that its document tells, as `docs/contributing/tests.md` asks.

On BB-Native, a case shows the failed check when `init` is no `BRIDGE_FUNC`. A row shows a second source that reads the table.
`twin_check.c` is the same bytes in the two repositories too. It fails each check once, with a row whose false variant passes, and the two backends give the same results.

### The versions

| Project | Release | Change |
| --- | --- | --- |
| Bridge | None | This record. No header, no entry and no layout changes. `BRIDGE_ABI` stays 1, and `BACKEND_ABI` stays. |
| BB-Native | v0.9.0 | `bridge_module.h`, the new readers and copies of the SDK, and their documents. Each macro of today stays. The backend does not change. |
| BB-Wasm | v0.11.0 | `bridge_module.h`, and its document. Each macro of today stays, with its name and its meaning. The backend and the accessors do not change. |
| BB-Native | v0.11.0 | The checks in each build, the entry `fail`, `BRIDGE_GET_ID` and `BRIDGE_SET_ID`. A sparse set or a direct-indexed type takes the whole id. |
| BB-Wasm | v0.13.0 | The same checks and macros, and a text that is a pointer stops the build. |
| Bridge-Host | None | It picks the backend by the format of the file already. |

No old macro goes, so no macro is an alias. The macros of BB-Native that take `api` are not the old form of this API.
They are the form for a module of BB-Native alone, and for code that runs outside a call of an export.

## 8. Conclusion

The decision is option C, in the form of *7. Tailor*.

- Option A comes back if the two backends must give a different API to a module on purpose.
- Option B comes back if a third backend comes, and the two headers drift in spite of the shared test modules.
- Option D returns when a module calls Bridge from a thread of its own, where no export set the table.
- Option E comes back if BB-Native changes the call of an export for another reason.
- Option F comes back if one project builds both backends, and the headers then sit side by side.

### The rulings of the owner

| Point | Ruling | The choice that it rejects |
| --- | --- | --- |
| Where the API lives | A header `bridge_module.h` of the same name in each backend, and this record in Bridge. | One header in Bridge: option B. |
| The names | Those of BB-Wasm, and new ones in upper case. | New names on both backends, and the names of today as aliases. |
| The table on BB-Native | One variable, set by `init` and by `reload` only, and `BRIDGE_MODULE` once in the module: *The table on BB-Native*. | A store at each export, or a context in each macro: option D. |
| A fault on BB-Native | A check in each build at each place where BB-Wasm traps. A failed check fails the call, and never the host. | An `assert`, which a build with `NDEBUG` drops, and which stops the host. |
| The scope | Each part of *The macros*, with the settings, `describe`, `alloc` and the bytes of a text. Only the parts of *What stays specific to each backend* stay specific. | The settings, `describe`, `alloc` and text left specific, to come one at a time. |
