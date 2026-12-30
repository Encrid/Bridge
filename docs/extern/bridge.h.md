# include/bridge.h

`include/bridge.h` is the header that a host needs, with `include/bridge_export.h`, which it includes.
It gives the 40 functions of the library for a host, and the structs that a host gives to them and gets from them.

## The library

A host links the built library: the shared library or the static library.
The shared library exports the 40 functions of this header and the 2 functions of `include/bridge_backend.h`: `docs/extern/bridge_backend.h.md`, *backend_open*.
`BRIDGE_API` of `include/bridge_export.h` marks each of them.

The shared library holds the os layer, mosl. It exports no function of mosl.
A program that links the static library `bridge.a` also links `os.a`, from the release of mosl for its target.
Each part of one process, such as Bridge, a backend and the host, pins the same release of mosl. Each binary keeps its own hidden copy.

A release ships `leaks.toml` for each target, beside the libraries and the headers.
`leaks.toml` names `bridge_create`, which takes a world, and `bridge_destroy`, which gives it back.
A host names the file in `[leaks] with`, so that `test --leaks` counts the worlds that its code takes.

Only the build of the library defines `BRIDGE_BUILDING`. A host does not define it.
What a host compiles with this header is a work based on Bridge: `readme.md`, *License*.

A host gives values in structs, and Bridge reads no file of the host.
Bridge has no default value: the host states each value. A field left at zero is unset, and Bridge refuses it by its name.
A count of an array can be zero, unless this document tells otherwise.
Each function that changes the world is `[[nodiscard]]`: the compiler warns when a host ignores its result.
The functions that only read are not: `bridge_list_modules`, `bridge_profile`, `bridge_usage`, `bridge_module_usage`, and those of *Reading the world*.

Call the functions of one world one at a time: a call starts after the call before it returns.
So call `bridge_load`, `bridge_unload`, `bridge_reload` and `bridge_set_order` between two phases, never while `bridge_run_phase` runs.

A call from another thread while a call of the world runs does nothing and writes no record.
A record would call the sink on that thread, during the call that runs.
The refused call gives 1, and each function that only reads gives -1.
Only a call from the sink comes during another call on its thread: *bridge_sink_fn_t*.
A call that overlaps `bridge_destroy`, or comes after it, is not defined, since the world is gone.

## The imports

The library imports only these functions from the system.
The first word is where the import is: `every` system, one system, or one system and one processor, for example `windows_aarch64`.
`tools/deps.py --check` compares this list with the imports of the built library.

```text
every            malloc
every            calloc
every            realloc
every            free
every            strcmp
every            strncmp
every            strchr
every            strstr
every            strpbrk
every            strcspn
every            memchr
every            strtoll
every            strtoull
every            qsort
linux            strlen
linux            memcpy
linux            memmove
linux            snprintf
linux            vsnprintf
linux            memset
linux            bcmp
linux            memcmp
linux            __errno_location
windows          _errno
windows          __stdio_common_vsprintf
windows          VirtualAlloc
windows          VirtualFree
windows          LoadLibraryW
windows          LoadLibraryExW
windows          GetFullPathNameW
windows          MultiByteToWideChar
windows          wcschr
windows          wcscpy
windows          GetModuleHandleExW
windows          GetProcAddress
windows          FreeLibrary
windows          CreateThread
windows          WaitForSingleObject
windows          CloseHandle
windows          GetCurrentThreadId
windows          QueryPerformanceCounter
windows          QueryPerformanceFrequency
windows          CreateEventA
windows          SetEvent
windows_x86_64   RtlMoveMemory
windows_x86_64   RtlFillMemory
linux            mmap
linux            mprotect
linux            munmap
linux            dlopen
linux            dlsym
linux            dlclose
linux            pthread_create
linux            pthread_attr_init
linux            pthread_attr_setstacksize
linux            pthread_attr_destroy
linux            sysconf
linux            pthread_join
linux            pthread_self
linux            clock_gettime
linux            pthread_mutex_init
linux            pthread_mutex_lock
linux            pthread_mutex_unlock
linux            pthread_mutex_destroy
linux            pthread_cond_init
linux            pthread_cond_signal
linux            pthread_cond_wait
linux            pthread_cond_timedwait
linux            pthread_cond_destroy
linux            pthread_condattr_init
linux            pthread_condattr_setclock
linux            pthread_condattr_destroy
windows          _initterm
windows          _initterm_e
windows          _initialize_onexit_table
windows          _register_onexit_function
windows          _execute_onexit_table
windows          _exit
windows          abort
windows          __acrt_iob_func
windows          __stdio_common_vfprintf
windows          fwrite
windows          VirtualProtect
windows          VirtualQuery
windows          GetLastError
windows          TlsGetValue
windows          Sleep
windows          InitializeCriticalSection
windows          EnterCriticalSection
windows          LeaveCriticalSection
windows          DeleteCriticalSection
windows_aarch64  _fpreset
```

## Why the library imports them

The list holds the imports of the optimized build, which is the build that ships.
A function of the runtime of the compiler is linked into the library, and is not an import.
`tools/deps.py --check` refuses an import that is not in the list, and a listed import that nothing imports.
It does not check a debug build: zig links its checks and its stack traces into that build, and they import more functions.

The C library is the one of the system, which the executable of the host chose.
On Windows, the build links the C runtime that zig carries.
Nothing of ours calls the imports of the startup code.
zig links its startup code into each shared library that it makes, and on Windows that code imports them.
They are in the list because they are imports all the same: a new one is a dependency that changed.

| Imports | Why |
| --- | --- |
| `malloc`, `calloc`, `realloc`, `free` | The library allocates records, their tables and copies of names outside a phase. It allocates nothing in a phase. |
| `strcmp`, `strncmp`, `strchr`, `strstr`, `strpbrk`, `memchr` | The library compares names of modules, phases, components and settings, and a name up to its namespace. `strchr` finds where a namespace or a version ends. `strstr` finds a field that a refusal already names. `strpbrk` finds an `@` or a `:` in the name of a system. `memchr` finds a zero byte in a name. |
| `strtoll`, `strtoull` | The schema reads the constants of a descriptor with them. |
| `strcspn` | The schema measures each word of the form of a field, to name the field of a refusal. |
| `__errno_location`, `_errno` | They give `errno` on Linux and Windows. `strtoll` and `strtoull` set it. |
| `strlen`, `memcpy`, `memmove` | The library measures names, copies values and names, and closes up a run of a table. On Windows, the library holds these functions itself. |
| `snprintf`, `vsnprintf`, `__stdio_common_vsprintf` | The library writes the text of a record. On Windows, the C runtime gives both functions as `__stdio_common_vsprintf`. |
| `memset` | The library makes a block zero. On Windows, the library holds this function itself. |
| `RtlMoveMemory`, `RtlFillMemory` | On Windows for x86-64, the library calls them for a long block. `memcpy` and `memset` do that from 512 bytes, and `memmove` from 65. |
| `qsort` | The library puts the types in the order of their names, and the ranges of the shares in the order of their first index. It also sorts the blocks of an image to find 2 that overlap. |
| `bcmp` | The compiler makes it of a compare of bytes for equality on Linux. |
| `memcmp` | The library finds the type of a name in the list of the types, which has the order of the names. On Windows, the library holds this function itself. |
| `VirtualAlloc`, `VirtualFree`, `mmap`, `mprotect`, `munmap` | The os layer reserves, commits and releases memory. |
| `LoadLibraryW`, `LoadLibraryExW`, `GetFullPathNameW`, `MultiByteToWideChar`, `wcschr`, `wcscpy`, `GetModuleHandleExW`, `GetProcAddress`, `FreeLibrary`, `dlopen`, `dlsym`, `dlclose` | The os layer opens the library of a backend or of a native module, finds a symbol in it, pins it, and closes it. On Windows it makes the path a wide string and finds a folder in it. |
| `CreateThread`, `WaitForSingleObject`, `CloseHandle`, `pthread_create`, `pthread_join` | The os layer starts and joins a worker thread. On Windows, `WaitForSingleObject` also waits for an event, and `CloseHandle` also closes one. |
| `pthread_attr_init`, `pthread_attr_setstacksize`, `pthread_attr_destroy`, `sysconf` | The os layer gives a worker thread its stack on Linux, in whole pages. |
| `GetCurrentThreadId`, `pthread_self` | The os layer gives the thread that runs, for a pinned module. |
| `QueryPerformanceCounter`, `QueryPerformanceFrequency`, `clock_gettime` | The os layer reads the clock that keeps a deadline, and its unit. |
| `pthread_mutex_init`, `pthread_mutex_lock`, `pthread_mutex_unlock`, `pthread_mutex_destroy` | The os layer makes, locks, unlocks and frees the mutex of an event on Linux. |
| `CreateEventA`, `SetEvent`, `pthread_cond_init`, `pthread_cond_signal`, `pthread_cond_wait`, `pthread_cond_timedwait`, `pthread_cond_destroy` | The os layer makes, sets, waits for and frees an event. `pthread_cond_timedwait` waits until a deadline. |
| `pthread_condattr_init`, `pthread_condattr_setclock`, `pthread_condattr_destroy` | On Linux, the event waits on a clock that only rises. |
| `_initterm`, `_initterm_e`, `_initialize_onexit_table`, `_register_onexit_function`, `_execute_onexit_table` | The startup code runs the initializers of the library, and keeps the table of what runs at exit. |
| `_exit`, `abort`, `__acrt_iob_func`, `__stdio_common_vfprintf`, `fwrite` | The startup code ends the process if the start fails, and writes what went wrong. |
| `VirtualProtect`, `VirtualQuery`, `GetLastError` | The startup code applies the relocations of the library. |
| `TlsGetValue`, `Sleep` | The startup code reads its thread-local storage, and waits for its start. |
| `InitializeCriticalSection`, `EnterCriticalSection`, `LeaveCriticalSection`, `DeleteCriticalSection` | The startup code guards its list of the functions that free thread-local storage. |
| `_fpreset` | The startup code sets the floating-point state on Windows for arm64. |

## The layouts

A host can be in any language that can call C.
Thus the header gives the size of each struct and the offset of each field, and asserts them.
The compiler adds no padding. A gap is a field `pad`, or `pad0`, `pad1` and `pad2` in a struct with more gaps.

Write zero into a gap. Bridge does not read it.
A pointer and a `size_t` have 8 bytes. The library has no build for a smaller pointer.

## BRIDGE_HOST_ABI

`BRIDGE_HOST_ABI` is the number of the host seam: the version of the structs and the functions of this header.
The number is 1.
A host gives the number that it was built against in `abi`, the first field of `bridge_config_t`.
`bridge_create` reads `abi` before any other field, and refuses a different number.

Each number of a seam of Bridge is 1 while its seam is not complete. Until then, a change of the seam keeps the 1.
When a seam is complete, its number changes at each change of a struct or of a meaning of the seam.

## BRIDGE_IDENTITY_MOST

`BRIDGE_IDENTITY_MOST` is the most bytes of the identity of a module, with no end byte: 127.
`bridge_load` and `bridge_reload` refuse a module with a longer identity: *A call refused*.
Thus a host that reads an identity, for example from a manifest, can refuse it first with the same limit.

## Settings

A setting is a key and a value of one of five kinds: a `bridge_setting_t`.
A deployment gives settings to a backend in `bridge_backend_t`, and to a module in `bridge_module_config_t`.

| Field | Content |
| --- | --- |
| `key` | The name of the setting. Not null, and once in the settings of a module. |
| `kind` | What the value is: an item of `enum bridge_setting_kind`. Zero is unset. |
| `pad` | 7 bytes of padding. |
| `v` | The value: a `bridge_value_t`. |

`bridge_value_t` is a union. `kind` tells which field of the union holds the value:

| `kind` | Field | Value |
| --- | --- | --- |
| `BRIDGE_BOOL` | `b` | A `bool`. |
| `BRIDGE_INT` | `i` | An `int64_t`. |
| `BRIDGE_FLOAT` | `f` | A `double`. |
| `BRIDGE_STRING` | `s` | A text that ends with a zero. |
| `BRIDGE_LIST` | `l` | A `bridge_setting_list_t`: the items, of one kind. |

`bridge_setting_list_t`, the type of `struct bridge_setting_list`, holds the items of a list:

| Field | Content |
| --- | --- |
| `item` | The kind of each item: `BRIDGE_BOOL` to `BRIDGE_STRING`. It can be 0 when `count` is 0, since a list of no item has no kind of item. |
| `pad` | 3 bytes of padding. |
| `count` | How many items the list has. |
| `items` | An array of `count` values of `bridge_value_t`, each of the kind `item`. It can be null when `count` is 0. |

A list holds values of one kind, and no list. Each item of a list of text is a text that ends with a zero.

## bridge_backend_t

`bridge_backend_t` is a backend of the deployment: a library that runs modules.

| Field | Content |
| --- | --- |
| `name` | The name of the backend. A module names the backend that runs it by this name. |
| `library` | The path or the name of the shared library of the backend. |
| `settings` | The settings of the backend, `setting_count` of them. |
| `setting_count` | How many settings `settings` holds. |
| `pad` | 4 bytes of padding. |

`bridge_create` opens the library of each backend, and starts the backend with its settings.
Bridge gives the settings to the backend unread. The backend refuses a key that it does not know.
A name with no folder goes to the search of the operating system.
On Windows, the folder of a library with a path is also searched for the libraries that it needs.
`docs/extern/bridge_backend.h.md` tells what the library of a backend holds.

A path is a sequence of bytes in UTF-8, on each system.

## Trust and isolation

The world is the trust boundary: the host, storage and the schedule.
A backend runs a module either as trusted code or as code that it does not trust.

An untrusting backend confines a module to the cells and the arena that it declared, and traps it if it reaches further.
So the module cannot read or write the memory of the world or of another module.
The wasm backend of BB-Wasm is one.

A trusting backend runs a module with the access of the host, for the speed of the hardware.
The native backend of BB-Native trusts its modules.

The confinement bounds what a module reaches, not what it does within its reach.
Bridge does not enforce the grants or the rules there: `docs/extern/bridge_abi.h.md`, *Rules*.

## bridge_budget_t

`bridge_budget_t` states how many of each thing a world can hold at one time, and how many bytes.
`bridge_create` takes the memory of the whole budget. A phase and a barrier take no more memory.
On Linux under the default overcommit, the system gives the pages as the world uses them; overcommit mode 2 takes the whole budget at `bridge_create`.
Zero is unset, and `bridge_create` refuses it.
A record names a key as a TOML file does: `[budget] entities` is `entities` of `budget`.

| Field | Content |
| --- | --- |
| `entities` | The size of the entity index. Index 0 is no entity, thus the world holds `entities` minus 1 entities. |
| `tables` | The tables at one time. A table holds the entities that carry one set of components: an archetype. |
| `types` | The declared types at one time: the components, and the structs, enums and bitmasks that their fields name. Each loaded module takes about 13 bytes of the memory of the host for each of them. |
| `systems` | The systems and the observers at one time. |
| `terms` | The most terms that one system or one observer can have. |
| `modules` | The modules that are loaded at one time. |
| `pad` | 4 bytes of padding. |
| `persistent` | The size of the persistent arena, in bytes. Each module takes a share of it. |
| `columns` | The size of the column region, in bytes: the rows of all the tables and sets, and the cells of the other components. |
| `sparse_sets` | How many components the world can keep in sparse sets, or `BRIDGE_NONE`. |
| `direct_indexed` | How many components can be direct-indexed, or `BRIDGE_NONE`. |
| `references` | The most fields of `bridge_ref_clear_t` and `bridge_ref_cascade_t` on entities at once, a field of 0 included, or `BRIDGE_NONE`: *References*. |
| `heap` | The size of the heap, in bytes: the lists and the strings of the components, or `BRIDGE_NONE`: *The heap*. |
| `messages` | The bytes of the messages that one call of the host applies, or `BRIDGE_NONE`: *The messages*. |

`entities`, `persistent` and `columns` are each at most `UINT32_MAX`, since an offset has 32 bits.
The shared memory is at most 4 GiB, since an offset into it has 32 bits.
A sparse set and a direct-indexed component keep something for each entity, carried or not.
Thus `bridge_create` takes their room, and `sparse_sets` and `direct_indexed` say how many there can be.

The table ids are `tables`, plus `sparse_sets` when it is a count, plus 1. The hash of the tables has at most 2147483648 places.
So the table ids are at most 2147483648 times `table_hash_fill`, divided by 100 and rounded down: 1073741824 at a fill of 50.
`tables` is at most that number, less the sparse sets and 1. `bridge_create` refuses more, with a record.

`types` is at most 1073741760, and `references` at most 4294967294.
A type that two modules declare counts once. A reload does not need room for the systems of a module two times.
While a reload moves the rows of a component to a new layout, the component counts two times against `types`.

### References

`references` sizes the index of references: 32 bytes for each field it counts, and 12 bytes and 2 bits for each entity.
A barrier counts the fields from the sets of the entities, before it moves a row. A field of 0 counts too.
With `BRIDGE_NONE`, there is no index: `declare` refuses a type with such a field, and `holders` refuses each call.
`bridge_usage` reports the count now, and its high-water after each barrier.
`docs/extern/bridge_abi.h.md`, *References*, tells what the index does.

### The heap

`heap` sizes a region of the shared memory, after the persistent arena: the items of each list and the bytes of each string.
Each list owns its blocks, and a barrier places and frees them: `docs/extern/bridge_abi.h.md`, *Lists*.
A block takes a multiple of 16 bytes, so `heap` is 16 at least, and Bridge rounds it down to a multiple of 16.
Bridge takes the smallest free range that fits, and merges the ranges that a barrier frees.
Bridge keeps a record of the blocks outside the shared memory: 32 bytes for each 16 bytes of `heap`.

The heap is a region apart from the persistent arena, since the arena never frees. So a host sizes the two apart.

With `BRIDGE_NONE`, the world has no heap, and a type with a list or a string is refused at `declare`.
`bridge_usage` reports the end of the last block, and its high-water, as for `columns`.

### The messages

`messages` sizes a batch in the host memory: the messages that the barriers of one call of the host apply.
Each message takes 8 bytes, a type index and a size, then its value rounded up to a multiple of 8.
The first barrier of the next call empties the batch. Until then, `bridge_read_messages` reads it.
A message is a value of a type of `BRIDGE_MESSAGE`, that no entity carries: `docs/extern/bridge_abi.h.md`, *send*.

With `BRIDGE_NONE`, the world has no batch, and a message type is refused at `declare`.
`bridge_usage` reports the bytes of the batch, and its high-water.

### Running out

This table tells what happens when a budget runs out:

| What runs out | Where | Result |
| --- | --- | --- |
| `entities`, or the `spawns` of a module | `spawn`, `clone` | The invocation fails. |
| The `persistent` share of a module | `alloc` | The invocation fails. |
| The `changes` of a module | `attach`, `detach`, `destroy`, `clone` | The invocation fails. |
| `types`, `systems`, `terms`, `sparse_sets`, `direct_indexed` | `declare`, `add_system`, `observe` | The init of the module fails. |
| `columns`, for a singleton or a direct-indexed component | `declare` | The init of the module fails. |
| `modules`, `persistent` | `bridge_load` | Bridge refuses the module. |
| The `spans` of a module | `declare`, `find`, `add_system`, `observe` | The init of the module fails. In a phase, the invocation that calls `find` fails. |
| The `spans` of a module, for its queries and its lists | A barrier | Bridge stops the module. |
| `tables`, `columns`, `references` | A barrier | Bridge does not apply the changes to an entity, and each module that asked one fails at that barrier. |
| `heap` | A barrier | The list of an attach or a clone is empty, and a `resize` keeps the old room. Each module that asked one fails at that barrier. |
| `messages` | A barrier | A send past the batch is not applied, and no observer hears it. Each module that asked one fails at that barrier. |
| The `log_ring` of a module | A line of the log | The ring drops the line, and a record counts it. |

An entity whose changes Bridge does not apply keeps its components and its values, and no observer hears of it.
Bridge places as many entities as fit, in the order of their first change.
Bridge never gives a row memory from outside `columns`.

No module asks a cascade, so no module fails for a holder that stays with a dead name: `docs/extern/bridge_abi.h.md`, *References*.
A host sees the full budget in `bridge_usage`. While such holders stay, each barrier and each change of an exclusive system tries each of them again, at about 0.08 microseconds for each.

## bridge_order_t

`bridge_order_t` is a pair of systems of one phase, in the order that they run.
A pair can also order two observers.

| Field | Content |
| --- | --- |
| `before` | The full name of the system that runs first. |
| `after` | The full name of the system that runs second. |

The full name of a system is the identity of its module without the version, a colon, and the name of the system.
For example, `game:actors:movement` is the system `movement` of the module `game:actors@1.0.0`.
A full name has no `@`, and has 1 to 127 bytes after its last colon: the name of the system.
Bridge refuses a pair unless it has two different full names of this form.

A pair can name a system that is not loaded.
Pairs make chains: if `a` runs before `b`, and `b` before `c`, then `a` runs before `c`, also while `b` is not loaded.
For a conflict of two systems of two modules, only the pairs and their chains count.
In one phase, a pair orders its two systems also when they do not conflict: `docs/extern/bridge_abi.h.md`, *Conflicts*.

A pair can also order two systems of one module, but it does not replace the order that the module states: `docs/extern/bridge_abi.h.md`, *Conflicts*.
A pair against that order makes a cycle, and the load or the reload fails.
`docs/extern/bridge_abi.h.md`, *Conflicts* tells when two systems conflict.

## bridge_range_t

`bridge_range_t` is a range of entity indices that the spawns of the modules leave alone, but one.

| Field | Content |
| --- | --- |
| `module` | The identity of the module whose spawns fill from the range, without the version, such as `game:net`. Null keeps the range for the host. |
| `first` | The first index of the range. |
| `count` | How many indices the range holds. |

The indices are `first` to `first` plus `count` minus 1, each from 1 to `[budget] entities` minus 1.
Two ranges share no index, and two ranges name two different modules.
The other indices form the common space, where each module that no range names spawns.

Each spawn there gets the lowest index that is free, so two worlds that spawn in the same order give the same ids.
When an entity of a range is destroyed, its index is free again in that range, with a generation 1 higher.
The module can be loaded or not. Its reload keeps the range, since a new version keeps the name.
Its load fails when the free ids of its range are fewer than its `spawns`, as a block fills whole at a load.
The host places an entity in any range with `bridge_spawn_at` and `bridge_spawn_in`.

With a range, `bridge_create` writes the entity index up to where the last range ends.
It takes two arrays of `[budget] entities` bits too. With no range, it takes neither.

A host places an id only through the ranges and `bridge_spawn_at`, and Bridge keeps no map of ids.
A project that maps ids of its own, for example a peer of another engine, keeps that map in the host.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A range that a module takes at run time | It is a hidden state. | One range must serve modules that the deployment cannot list. |
| An index of the common space that the host names | The allocator can give that index out, so two runs differ. | The allocator can hold back each index that the host names, at no cost to a spawn. |
| A range of low ids kept for Bridge, as flecs keeps one for its components | Only index 0 is kept, for the singletons. Each other range is stated: Explicit, Minimal. | A part of Bridge must keep ids of its own. |
| A floor under each index that a spawn gives, as `start_from` of EnTT | A range of the host keeps the same indices out of the spawns of the modules: Minimal. | None: a range of the host gives it. |
| A destroy that states the next generation, as `destroy(e, version)` of EnTT | `bridge_spawn_at` places an id with a stated generation: Minimal. | A host must set the generation of an index that it does not place. |

## bridge_config_t

`bridge_config_t` is a deployment: all that `bridge_create` makes a world of.

| Field | Content |
| --- | --- |
| `abi` | `BRIDGE_HOST_ABI`. It is the first field, and stays the first. |
| `pad2` | 4 bytes of padding. |
| `backends` | The backends, `backend_count` of them. A backend runs each module, thus a deployment has one at least. |
| `backend_count` | How many backends `backends` holds. |
| `pad0` | 4 bytes of padding. |
| `phases` | The names of the phases, `phase_count` of them. |
| `phase_count` | How many names `phases` holds. |
| `pad1` | 4 bytes of padding. |
| `order` | The pairs of systems in the order that they run, `order_count` of them. |
| `order_count` | How many pairs `order` holds. Zero is no pair. |
| `threads` | How many threads run a phase. The thread that calls `bridge_run_phase` counts. Zero is unset. |
| `budget` | The budget of the world: a `bridge_budget_t`. |
| `profile` | Whether Bridge times each system and observer for `bridge_profile`: an item of `enum bridge_flag`. |
| `validate` | Whether Bridge checks each column for a write no running system declared: an item of `enum bridge_flag`. |
| `track_changes` | Whether Bridge keeps a number for each column, for the terms of `BRIDGE_CHANGED`: an item of `enum bridge_flag`. |
| `pad3` | 1 byte of padding. |
| `observer_passes` | The most barriers that one call runs in a row: *Observer passes*. Zero is unset. |
| `stack` | The size of the stack of each thread of the world, in bytes: *The threads*. Zero is unset. |
| `table_growth` | The room that a table asks for when it grows, in percent of its room: *The tables of storage*. Zero is unset. |
| `table_hash_fill` | The most fill of the hash of the tables, in percent: *The tables of storage*. Zero is unset. |
| `table_retry` | The rows that a table asks for again, in percent of its last ask: *The tables of storage*. Zero is unset. |
| `table_keep` | How many barriers in a row a table stays with no row before storage frees it: *The empty tables*. Zero is unset. |
| `ranges` | The ranges of ids, `range_count` of them: *bridge_range_t*. |
| `range_count` | How many ranges `ranges` holds. Zero is no range. |
| `failure_gap` | The least milliseconds between two records of one failure: *Failures*. `BRIDGE_NONE` writes a record for each failure. Zero is unset. |
| `clock` | The clock of the host: *The clock*. Null is the clock of the platform. |
| `clock_ud` | The value that Bridge gives to each call of `clock`. It is null when `clock` is null. |

A phase is a name, and nothing more. Bridge has no phase of its own, thus a deployment declares one at least.
Each name of a phase is different, and not empty.
The host calls the phases in the order that it wants, as often as it wants.

### The clock

`bridge_clock_fn_t` is `uint64_t (*)(void *ud)`. It gives the time of the host in nanoseconds, the unit of `os_get_now`.
Its time only rises or stays, and each thread of the world can call it at the same time.
Bridge reads time only through it: the gap of *Failures*, and the time of `bridge_profile`.
With a null `clock`, Bridge reads `os_get_now` of the library of the platform.
Bridge refuses a deployment with a `clock_ud` and no `clock`.

A clock of the host that goes back cannot be refused, as it runs. So Bridge keeps the last time that it read, and uses it in place of the lower time.
At the end of each batch of systems, Bridge writes a record of the reads that went back, at the level `BRIDGE_WARN`. The end of the world writes one too. The gap of *Failures* holds it back as it holds a failure.

### The threads

The world keeps `threads` minus 1 threads of its own for as long as it exists.
Each of them has a stack of `stack` bytes at least. The operating system can round the size up to its unit and to its least stack.
At `threads` of 1, the thread of the host runs all the systems, in an order that never changes.

The thread of the host runs systems too, on the stack that the host gave it.
A backend that runs a module on a stack of its own needs a bound below `stack`, for example `max_wasm_stack` of BB-Wasm.
If the operating system cannot start a thread with this stack, `bridge_create` fails: *Out of memory*.

### Observer passes

A barrier runs the observers of what it applied, and what they queue applies at the next barrier: `docs/extern/bridge_abi.h.md`, *observe*.
`observer_passes` is the most barriers that one call of the world runs in a row.
After a barrier whose observers queued a change, the next barrier runs at once, until `observer_passes` barriers ran.
At 1, a call runs one barrier, and a chain of three observers takes three calls. At 3, the chain ends in one call.

Each of these barriers is a whole barrier. It applies the changes, runs the observers, counts the failures and gives the lines of the logs.
Each one counts in `barriers`.

### The tables of storage

`table_growth`, `table_hash_fill` and `table_retry` tune the tables of storage: the memory that they take against the time that they take.

When a table grows, it asks for its room times `table_growth`, divided by 100: at 150, half as much room again.
At 100, the table asks only for the rows that it needs. `bridge_create` refuses a `table_growth` below 100.
The room that a table does not use yet is part of `[budget] columns`, and no other table can take it.

Storage finds the table of an archetype through a hash. `table_hash_fill` is the most part of the places of the hash that the tables fill, in percent.
It is 1 to 99, since a full hash would not end a search. A lower fill takes more memory, and finds a table in fewer steps.

When `[budget] columns` cannot hold all the new rows of a table at a barrier, the table asks for fewer rows.
Each new ask is `table_retry` percent of the last one, until one fits. Then a search between that ask and the first looks for more rows that fit.
A low value finds a fit in few asks when little room is left. A high value leaves a short search when most rows fit. It is 1 to 99.

### The empty tables

A table with no row at the end of a barrier is empty. Storage keeps it for `table_keep` barriers in a row, the barrier that emptied it included, then frees it.
At 1, storage frees it at the barrier that emptied it.

An empty table keeps its id and the queries that match it, so a row that comes back costs no new table.
It gives back its block of columns, so it holds no room of `[budget] columns`.
A system still finds it in its spans, with 0 rows, until storage frees it.

Storage frees an empty table before its time in these cases:

- A new archetype finds no table id under `[budget] tables`. Storage then frees the oldest empty table, and makes the new one.
- An unload or a reload removes a type. Storage then frees each empty table.

A load or a reload that Bridge refuses frees none, since a refused call changes nothing.

Thus a kept table never makes a change fail that would fit at 1. A higher value saves the work of a table that empties and fills again.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A pool of empty blocks of one size, as Unity keeps its chunks | A block fits its table, so Bridge has no fixed block size: Minimal. | Storage takes blocks of one fixed size. |
| Empty tables kept apart from the walk of a query, as flecs keeps them | A kept table stays in the spans with 0 rows, so the spans do not change while it is empty: Fast. | Walks of kept tables cost more, in a measure, than a write of the spans at each empty and fill. |
| An index from each component to its tables, to match a new table, as Bevy and Unity keep it | Storage tests a new table against each query once, when it makes the table, and a kept table makes that rarer: Minimal. | That match shows in a profile, at a barrier that makes many tables. |

## bridge_phase_name_t

`bridge_phase_name_t` maps a name of a phase that a module uses to a phase of the deployment.
The author of a module did not see the deployment, thus a module can use other names than the deployment.

| Field | Content |
| --- | --- |
| `from` | The name that the module uses. |
| `to` | The name of a phase of the deployment. |

If no map holds a name, Bridge looks for the name, as it is, among the phases of the deployment.
A load refuses a map with an empty name, a name that two maps hold, or a phase that the deployment did not declare.
It also refuses two maps onto one phase.

The phases of one module stay different phases of the deployment.
Thus a barrier always separates two systems that a module put in two phases.
A system that names a phase as it is fails to register if a map of its module puts another name onto that phase.

## bridge_flag

`enum bridge_flag` is the value of a key that is yes or no, of the deployment or of a module.
A key left at zero is unset, and `bridge_create` or a load refuses it: Bridge does not take it for no.

| Item | Value |
| --- | --- |
| `BRIDGE_UNSET` | 0: nobody stated the key. |
| `BRIDGE_TRUE` | 1: yes. |
| `BRIDGE_FALSE` | 2: no. |

## BRIDGE_NO_LIMIT and BRIDGE_NONE

Where none is a correct value, two constants state it. They are different, since they say opposite things:

| Constant | Value | Meaning |
| --- | --- | --- |
| `BRIDGE_NO_LIMIT` | -1 | A limit that is none: the module can use all that there is. |
| `BRIDGE_NONE` | -2 | A reservation that is none: the module gets nothing. |

Each key takes one of the two. A load refuses the other one, and each other number below zero.

## bridge_on_error

`enum bridge_on_error` states what the loss of a module costs the deployment. Zero is unset.

| Item | Meaning |
| --- | --- |
| `BRIDGE_FAIL` | The world stops when the module fails to load, when Bridge stops the module, and when a failed reload stops it. |
| `BRIDGE_SKIP` | The world goes on without the module. |

A config that Bridge refuses before the module exists stops nothing: `on_error` does not apply to it.
A stopped world refuses `bridge_run_phase`, and each load, unload and reload of a module other than the one that stopped it.
It takes a list of `bridge_reload` that has that module, with the other modules of the list.

A load or a reload of that module lets the world run again, if it succeeds.
An unload of that module lets the world run again, without it.
If another module of `BRIDGE_FAIL` stopped in the meantime, the world stays stopped for that one, with a record that names it.
`bridge_list_modules` and `bridge_destroy` work on a stopped world.

### How a host learns of a stop

The result of a call tells what the call did. It does not tell that the last barrier of the call stopped the world.
A host learns of the stop in two ways:

- During that call, the sink gets the record `the world has stopped: <reason>`: *A stopped world*.
- The next `bridge_run_phase` gives 1, with a record of the same text.

A module of `BRIDGE_SKIP` that Bridge stopped shows as `BRIDGE_STOPPED` too, so `bridge_list_modules` does not tell a stop of the world.

## bridge_module_config_t

`bridge_module_config_t` is what a module is to the deployment.
The host makes one flat struct of the values that the author of the module states and the values that the deployment states.
The host states each field: zero is unset, and a load refuses it. A count of an array can be zero.

| Field | Content |
| --- | --- |
| `identity` | The identity of the module: `namespace:name@version`, for example `tri:triangle@0.1.0`. It has one `:` and one `@`, in this order, and no empty part. At most `BRIDGE_IDENTITY_MOST` bytes. |
| `abi` | The number of the module seam that the module was built against: `docs/extern/bridge_abi.h.md`, *BRIDGE_ABI*. |
| `reloadable` | `BRIDGE_TRUE` if the author of the module states that a reload can replace it. |
| `hot_reload` | `BRIDGE_TRUE` if the deployment lets `bridge_reload` replace the module. It cannot allow what `reloadable` forbids. |
| `pinned` | `BRIDGE_TRUE` if each system and observer of the module runs on the thread that loaded it. |
| `on_error` | What the loss of the module costs: an item of `enum bridge_on_error`. |
| `element_limit` | The most elements that the reference tables of the module can hold, or `BRIDGE_NO_LIMIT`. |
| `max_system_failures` | The count of failures of one system or observer at which Bridge stops the module, or `BRIDGE_NO_LIMIT`. |
| `work_limit` | The work that one invocation of a system can do, in the units of the backend, or `BRIDGE_NO_LIMIT`. |
| `memory_limit` | The most bytes that the own memory of the module can have, or `BRIDGE_NO_LIMIT`. It bounds the memory only, and not the reference tables. |
| `init_timeout` | The longest time of one call of `init`, in nanoseconds, or `BRIDGE_NO_LIMIT`. |
| `reload_timeout` | The longest time of one call of `reload`, in nanoseconds, or `BRIDGE_NO_LIMIT`. |
| `shutdown_timeout` | The longest time of one call of `shutdown`, in nanoseconds, or `BRIDGE_NO_LIMIT`. |
| `log_level` | The highest level of a line that the module writes: 1 to `BRIDGE_LEVEL_MOST`. |
| `split` | How many slices a system of `BRIDGE_RUN_SPLIT` runs in, 1 to 255. 0 is unset, and means 1. |
| `pad1` | 2 bytes of padding. |
| `scratch` | The size of the scratch arena of the module, in bytes. |
| `log_ring` | The size of the log ring of the module, in bytes: one record of 32 bytes at least. The ring holds the largest power of 2 of records that this size has room for. |
| `spans` | The size of the span region of the module, in bytes. Bridge rounds what the region must hold up to a multiple of 8. |
| `spawns` | How many entity ids the module can take between two barriers, or `BRIDGE_NONE`. |
| `persistent` | The share of the persistent arena of the module, in bytes, or `BRIDGE_NONE`. Bridge rounds the share up to a multiple of 8, and the rounded share must fit. |
| `changes` | How many bytes of changes the module can queue between two barriers, or `BRIDGE_NONE`. |
| `read` | The components of other namespaces that the module can read, `read_count` of them. |
| `read_count` | How many names `read` holds. |
| `pad2` | 4 bytes of padding. |
| `write` | The components of other namespaces that the module can write, `write_count` of them. |
| `write_count` | How many names `write` holds. |
| `pad3` | 4 bytes of padding. |
| `config` | The name of the component that the settings of the module fill, or `BRIDGE_NO_CONFIG`. Null is unset. |
| `settings` | The settings of the module, `setting_count` of them. |
| `setting_count` | How many settings `settings` holds. |
| `pad4` | 4 bytes of padding. |
| `phases` | The maps of the names of phases that the module uses, `phase_count` of them. |
| `phase_count` | How many maps `phases` holds. |
| `pad5` | 4 bytes of padding. |
| `losses` | The names of what a reload accepts to lose, `loss_count` of them. |
| `loss_count` | How many names `losses` holds, or `BRIDGE_NONE`. |

The namespace of a module is the part of its identity before the colon.
Bridge finds a loaded module by its identity without the version.
Thus a load refuses a module whose identity without the version is loaded already.

Bridge reads a module config, and what it points to, only during the call of `bridge_load` or `bridge_reload` that gets it.
Thus the host can free the config when the call returns.

### The limits

`max_system_failures`, `work_limit`, `memory_limit`, `element_limit` and the three timeouts are limits.
A limit above zero, and some other keys, demand a capability of the backend:

| Key | Capability |
| --- | --- |
| `work_limit` above zero | `BACKEND_WORK_LIMIT` |
| `memory_limit` above zero | `BACKEND_MEMORY_LIMIT` |
| `element_limit` above zero | `BACKEND_ELEMENT_LIMIT` |
| A timeout above zero | `BACKEND_TIMEOUT` |
| `hot_reload` of `BRIDGE_TRUE` | `BACKEND_RELOAD` |

A reference table is a list of references that a backend keeps for a module, for example a table of functions of WebAssembly. It is no table of storage.

A load refuses a config that demands a capability that its backend does not have. Bridge does not give less than a config asks.
`BRIDGE_NO_LIMIT` demands nothing, thus the backend can compile the module with no count and no check in it.
`docs/extern/bridge_backend.h.md`, *backend_capability* tells what each capability promises.

Bridge sets `work_limit` again before each invocation of a system: it bounds one invocation.
A timeout bounds one call of the export of its name. `memory_limit` and `element_limit` are ceilings for the life of the instance.
A system that never returns, with no work limit, holds `bridge_run_phase` for ever.
A work limit stops a system at the same place on each run. A timeout can stop a call on a slow machine, and not on a fast one.

Thus a deployment that must give the same results on each machine sets each timeout to `BRIDGE_NO_LIMIT`.

### Failures

Bridge counts each system and each observer alone against `max_system_failures`.
An invocation that fails adds 1 to the count of its system. An invocation with no failure subtracts 1, down to zero.
The module also has a count of its own.
A barrier adds 1 to it when the barrier cannot apply a change of the module, or refuses a destroy of the module.
A barrier that applies all the changes of the module subtracts 1, down to zero.

Each failure writes a record at once, when it happens: *A phase*.
A system, an observer, and each kind of fault of a module at a barrier, have records of their own.
`failure_gap` of `bridge_config_t` is the least time between two records of one of them, in milliseconds.
A failure inside the gap writes no record, and Bridge counts it as held back.
The next record of that failure ends with `. Held back since the last of these lines: <count>`.
`BRIDGE_NONE` writes every record, and holds none back.

A record of a barrier fault tells a number of changes. A record held back adds its number to a sum of the gap.
The next record then tells `<number>, and <sum> more in <count> records held back`.
Bridge tells each count that is still held when the module stops, is unloaded or is reloaded, and when the world is destroyed.
That record gives no reason, only `system '<system>' failed` or `observer '<observer>' failed`.
It ends with `. Held back since the last of these lines: <count>`, or with `: <sum> in <count> records held back since the last of these lines`.

Bridge refuses 0, and each value below 0 other than `BRIDGE_NONE`.
The gap changes only the records: each failure counts as before.

When a count gets to `max_system_failures`, Bridge stops the module at the next barrier.
An image can put a count at the limit, if the module of its world had a higher one. The next failure then stops the module.

A stopped module runs no system and no observer, and its components stay. A reload brings it back, and an unload removes it.
The barrier that stops the module gives its log lines to the sink of the host after the record of the stop.
These include the lines that a system or an observer wrote before it failed. A full log ring drops lines, and a record counts them: *Running out*.

### The private memory

`scratch`, `log_ring` and `spans` size the private memory of the module: `docs/extern/bridge_abi.h.md`, *The memories*.
Together they are at most 4 GiB, since an offset into the private memory has 32 bits.
`spans` holds what each barrier writes for the module.
That is a cell for each type it declared in each table id, the spans of its queries, and the lists of its observers.

Each module needs 72 bytes for the ranges that it owns, also with no type and no system.
A load and a reload with fewer bytes are refused before the first call of the module.
A module takes the other room at the call that gives it a slot:

- For a type, a cell in each table id, 20 bytes more, and a byte for each system and each observer.
- For a system or an observer, 8 bytes, and a byte for each type.

`declare`, `find`, `add_system` and `observe` refuse a slot that has no room.
The reason gives the bytes for the slots until that call, so a later call can need more.
To find the bytes for all, load the module once with large `spans`, and read `spans_peak`: *bridge_module_usage*.

The row counts and the blocks of the tables are in the shared memory, so `spans` needs no room for them.
The count of table ids is `[budget] tables` plus `[budget] sparse_sets` plus 1, and `BRIDGE_NONE` counts as 0.

Bridge stops a module whose spans no longer hold what its queries match.
In a `shutdown`, a query or a list of an observer that finds no room is empty. A record says so first.
The columns and the entity index still give each row.

A list of an observer holds one entry of 16 bytes for each entity that it hears at a barrier.
Each entry comes from a change that the barrier applies, or from an entity that an unload, a reload or a release changed.
Each change takes 24 bytes or more of `changes` of the module that queued it: *The reservations*.
Thus the `changes` of the modules that an observer hears bound its list at a barrier.
A module that makes many changes can spread them over barriers with `changes_left`, and a system with a query walks many entities with no list.

A list of an observer of a message holds the values of the messages of a barrier.
It has room for `spans` divided by 16 messages at most, whatever their size. Bridge stops the module when a barrier has more.

The author of a module states a value for `spans`, and the deployment can correct it. A reload that states more gets more.

### The reservations

`spawns`, `persistent` and `changes` reserve room for the module alone.
Thus what a module gets does not depend on the modules that ran beside it.

- `spawns`: Bridge sets these ids aside at each barrier. They are entities with no component, and they count against `entities`. Each slice of a module with a split system gets `spawns` ids of its own, and a load that does not find them all fails.
- `persistent`: the share must fit in one piece of what is left of the arena. A reload can state more, but not less.
- `changes`: each `attach`, `detach` and `destroy` takes 24 bytes, and an attach also takes its value, rounded up to 8 bytes. `BRIDGE_CHANGE_BYTES` gives these bytes, and `changes_left` of the header tells how many bytes are left: `docs/extern/bridge_abi.h.md`, *bridge_header_t*.

At an unload, the share of the module goes back to the arena. No row keeps a string in a share, since a string lies in the heap.

### The settings of a module

Before `init` and before `reload`, the module reads its settings in its scratch arena: `docs/extern/bridge_abi.h.md`, *The settings*.
Thus a module declares types and registers systems from its settings.
The first barrier ends the list.

The settings of a module also fill one component of the module: the struct that `config` names.
The module declares that struct in its `init`, as a singleton: `docs/extern/bridge_abi.h.md`, *Storage layouts*.
After `init`, Bridge writes each setting into the field that its key names. A field that no setting names is zero.

After the load, the component is the state of the module. A system with a grant can change it.
A reload does not write the settings again. A component holds the settings of one module at a time.

A module with no settings component states `BRIDGE_NO_CONFIG`, the text `none`.
No component has that name, since the name of each component has a namespace.
Such a module can get settings too: in `init` and in `reload`, and Bridge writes no component.

A setting fills a field by the type of the field:

| Field | Setting |
| --- | --- |
| A `bool` | `BRIDGE_BOOL`. |
| An integer or a `char` | `BRIDGE_INT`, if the field holds the value. |
| A `float` or a `double` | `BRIDGE_FLOAT`, or `BRIDGE_INT`. |
| An enum | `BRIDGE_INT`: the value of a constant of the enum. Or `BRIDGE_STRING`: the name of a constant of the enum. |
| A bitmask | `BRIDGE_INT` whose each bit is a bit of a constant of the bitmask. No setting sets bit 63, because `BRIDGE_INT` is signed and a value below 0 is refused. |
| An array of `char` | `BRIDGE_STRING`: the bytes and a zero after them, if they fit. |
| A `bridge_text_t` | `BRIDGE_STRING`: Bridge copies the text into a block of the heap, which the field owns. |
| An array of `N` items of another type | `BRIDGE_LIST` of `N` items. Item `i` of the list fills item `i` of the array by the rule of its type. |
| A struct | No setting fills it. |

A list fills an array of its count only. An array states no count, so an item that no setting fills would mean "none" by its zero.
A list of any length suits a module that reads it in `init`, and keeps what it needs.

### The grants

`read` and `write` are the grants of the module: `docs/extern/bridge_abi.h.md`, *Grants* tells what each allows.
If two modules can write one component, their systems can conflict. Then the deployment orders them with `order`.

### A pinned module

`pinned` is a key of the author: a module that drives something that one thread must drive, for example a window, states it.
`bridge_load` calls `init` on the thread that calls it. The systems and observers of a pinned module run on the thread that calls `bridge_run_phase`.
While a pinned module is loaded, call each function from the thread that loaded the module.
Bridge refuses `bridge_run_phase`, `bridge_load`, `bridge_unload`, `bridge_reload` and `bridge_destroy` from another thread.
Pinned modules run one after another, since they share one thread.

A module with a system of `BRIDGE_RUN_PINNED` holds the host to the same rule: `docs/extern/bridge_abi.h.md`, *A pinned system*.

### The losses

`losses` names what a reload of the module accepts to lose: `docs/extern/bridge_abi.h.md`, *When a type changes*.
A name is a component and its field, for example `game:Position.z`, or `game:Body.at.z` one level down.
For the rows of a toggle that are off, the name is the component alone, for example `game:Shield`.
A reload fails for a loss that is not in `losses`, and for a name in `losses` that it does not lose.
A load loses nothing, thus a load states `BRIDGE_NONE`.

## bridge_artifact_t

`bridge_artifact_t` is a module to load or to reload.

| Field | Content |
| --- | --- |
| `cfg` | What the module is to the deployment: a `bridge_module_config_t`. |
| `backend` | The name of the backend that runs the module: one of the backends of the deployment. |
| `bytes` | The image of the module, `len` bytes, or null. |
| `len` | How many bytes `bytes` holds. |
| `path` | The path of the module, or null. |

Bridge gives `bytes`, `len` and `path` to the backend unread.
A backend that needs the bytes or the path, and gets null, refuses the module.
Bridge does not find modules: the host finds each module, and gives it to `bridge_load`.

## bridge_record_t

`bridge_record_t` is a record: what Bridge tells the host. Bridge writes no file.
The sink of the world gets each record.

| Field | Content |
| --- | --- |
| `identity` | The identity of the module that the record comes from or is about, or null. |
| `system` | The name of the system or the observer that the record comes from, or null. |
| `text` | The text, `len` bytes. A zero does not always follow it. |
| `len` | How many bytes `text` has. |
| `barriers` | How many barriers the world had made when the record was made. |
| `place` | The place of the system in its phase, from 0. Zero in a record of Bridge. |
| `arg` | The two numbers of a line of a module: `docs/extern/bridge_abi.h.md`, *The log*. Zero in a record of Bridge. |
| `level` | The severity of the record: 0 to 7. Lower is worse. |
| `pad` | 3 bytes of padding. |

A record of Bridge that names a module in its text can have a null `identity`.
A line of the log of a module has the `barriers` and the `place` that the module wrote.

`enum bridge_level` names five severities of syslog, RFC 5424, by their numbers. 0 is the worst, and 7 is the most detail.

| Item | Value |
| --- | --- |
| `BRIDGE_ERR` | 3: an error. |
| `BRIDGE_WARN` | 4: a warning. |
| `BRIDGE_NOTICE` | 5: a normal but significant condition. |
| `BRIDGE_INFO` | 6: information. |
| `BRIDGE_DEBUG` | 7: detail. |

`BRIDGE_LEVEL_MOST` is 7: the highest level.
A module can write each of the eight levels: `docs/extern/bridge_abi.h.md`, *The log*.

### bridge_sink_fn_t

`bridge_sink_fn_t` is the sink: the function of the host that gets each record.
`ud` is the pointer that the host gave to `bridge_create`, and `r` is the record.

- Bridge calls the sink one time for each record.
- Bridge calls the sink only on the thread that called a function of the world, thus the sink of a world needs no lock.
- A record and its text are good only during the call. To keep a line, copy it.
- Bridge gives the lines of the logs to the sink at each barrier, after the systems of the phase returned.
- A module whose `init` or `reload` fails gives its lines too, before the record of the failure.
- The sink can call `bridge_list_modules`. An identity that it gives there is good only during that call of the sink.
- If the sink calls another function of the world, the function does nothing, gives 1, and writes no record.

A function gives its result. A record tells why. `bridge_list_modules` tells what runs.

## bridge_module_info_t

`bridge_module_info_t` is a loaded module, as `bridge_list_modules` tells it.

| Field | Content |
| --- | --- |
| `identity` | The identity of the module. It stays good until the next load, unload or reload. |
| `state` | Whether the module runs: an item of `enum bridge_state`. |
| `split` | How many slices its split systems run in: `split` of `bridge_module_config_t`. 1 for a module that does not split. |
| `pad` | 6 bytes of padding. |

| Item | Meaning |
| --- | --- |
| `BRIDGE_RUNNING` | The module runs. |
| `BRIDGE_STOPPED` | Bridge stopped the module. Its systems and observers do not run, and its components stay. |

Bridge stops a module at its failure budget, a module whose spans no longer fit, and a module whose reload failed with no old instance.

## bridge_profile_row_t

`bridge_profile_row_t` is the time of one system or observer, as `bridge_profile` tells it.

| Field | Content |
| --- | --- |
| `name` | The name of the system or observer, as `module:name`. |
| `calls` | How many times the system or observer ran. A system that asks to run again counts each run, and a system that ended counts no more. |
| `nanos` | The nanoseconds the system or observer spent since its load. |

The counts are the sum since the module loaded. A host reads them twice and subtracts for a window.

## bridge_module_usage_row_t

`bridge_module_usage_row_t` is what one module uses of the budget and of its span region, as `bridge_module_usage` tells it.
Each number of the budget is the module's own. `persistent` of the rows sums to `persistent` of `bridge_usage`, and `systems` with `observers` sums to its `systems`.
`entities` of `bridge_usage` is the sum of `entities` of the rows, and the other entities of the world, with each husk.

| Field | Content |
| --- | --- |
| `identity` | The identity of the module. |
| `persistent` | The bytes of the persistent arena that the module holds now. A reload that states more adds to them, and an image brings its own number. |
| `systems` | The systems that the module registered. |
| `observers` | The observers that the module registered. |
| `entities` | The entity ids that the module holds for its next spawns, in each of its slices. |
| `spans` | The size of the span region of the module, in bytes: *The private memory*. |
| `spans_peak` | The most bytes of the span region that one barrier wrote for the module, since its load or its reload. It counts the places that moved spans left too, so `spans` of that size is enough for the barrier. 0 before the first one. |
| `pad` | 4 bytes of padding. |

## bridge_create

`bridge_create` makes a world of a deployment. It loads no module.

| Parameter | Content |
| --- | --- |
| `cfg` | The deployment. |
| `sink` | The function that gets each record. |
| `ud` | A pointer that Bridge gives to `sink` with each record. |

1. Bridge reads `abi` of `cfg`.
2. Bridge opens the library of each backend, finds its entries, and starts the backend with its settings.
3. Bridge takes the phases and the pairs of `order`.
4. Bridge starts the threads of the world.
5. Bridge makes the shared memory and the storage of the budget.
6. Each backend adopts the shared memory.

The result is the world, or nullptr if the deployment cannot start.
If `sink` or `cfg` is null, the result is nullptr, with no record.
Else the sink gets a record that tells why: *The deployment*.

## bridge_destroy

`bridge_destroy` destroys a world.

| Parameter | Content |
| --- | --- |
| `w` | The world, or null. |

1. Bridge calls `shutdown` of each loaded module, each under its `shutdown_timeout`.
2. A `shutdown` that fails is a record, and the destruction continues.
3. Bridge destroys the modules, the storage, the threads and the backends.
4. Bridge closes the library of each backend. It first pins a library whose backend does not state `BACKEND_UNLOAD`. That library stays, and the next world uses it.

Bridge states no order between modules. A host that needs one calls `bridge_unload` for each module, in its order, before `bridge_destroy`.

Step 3 destroys each husk with the storage. Thus a `shutdown` releases what its module keeps in its components of `BRIDGE_ON_DESTROY_KEEP`.

The result is 0 when the world is gone, and for a null `w`.
The result is 1 if a pinned module is loaded and the call comes from another thread, or if the sink calls it.
Then Bridge destroys nothing, and the world stays whole. Call again from the thread that loaded the module, after the sink returns.
A host that ignores the result can lose a world that stays.

Do not call `bridge_create` or `bridge_destroy` from `DllMain`, or from a destructor that runs while Windows unloads a library.
At `threads` above 1, `bridge_destroy` waits for each thread of the world to end, and `bridge_create` does so when it fails.
Windows lets no thread end while such a function runs. So the call never returns.
A library that keeps a world exports a function that destroys it, and its user calls that function before `FreeLibrary`.

A process can end while a world is there. Its threads end with it, and no `shutdown` runs.

## bridge_load

`bridge_load` loads a module onto a world.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `a` | The module. |

1. Bridge checks the config of the module against the deployment and against the backend. It checks each setting.
2. Bridge makes a record of the module, takes its share of the arena, and sets ids aside.
3. The backend compiles the image, and makes an instance with the memories that the module imports. Bridge puts the settings in the scratch arena.
4. Bridge calls `init` under `init_timeout`. `init` declares the types, and registers the systems and the observers.
5. Bridge finds the export of `shutdown`, then of each system and observer, and of `reload`.
6. The load fails if the orders make a cycle, or if two systems conflict and nothing orders them. `docs/extern/bridge_abi.h.md`, *Conflicts* tells which order counts.
7. Bridge writes the settings into the component that `config` names.
8. A barrier applies what `init` queued, and writes the spans of the module.

The result is 0 if the module is loaded. Else the result is 1, with a record, and the module is not in the world.

An observer that hears the last barrier can stop the world, and the result is 0 then: *How a host learns of a stop*.
From the sink, the result is 1, with no record.
A config that is refused before the module exists stops nothing. A failure after that, also of its settings, stops the world if `on_error` is `BRIDGE_FAIL`.

A load that fails leaves the storage as it was, with the free ids in their order and at their generations.
So the next spawn gives the id that it would give without that load, and `bridge_checksum` is the same.
An id that the failed `init` spawned names no entity, and a later spawn can give the same id. Do not keep it.

If the load fails after `init` gave 0, Bridge calls `shutdown` under `shutdown_timeout` before it destroys the instance.
Thus the module stops what its `init` started. A load that fails because `shutdown` is missing calls none.
That `shutdown` sees a world with no entity: `docs/extern/bridge_abi.h.md`, *The span region*.

The module comes after the modules that loaded before it. A barrier applies what was queued in the order the calls ran.
When two modules conflict, the order of the loads decides which load fails. The record names the two systems.

## bridge_unload

`bridge_unload` removes a module from a world.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `identity` | The identity of a loaded module, with its version. |

1. Bridge calls `shutdown` under `shutdown_timeout`, and applies what the module queued.
2. The systems and the observers of the module leave. They hear nothing of what the `shutdown` changed.
3. Each component that no other loaded module declares goes, by its `on_unload`.
4. Bridge releases the ids that it held ready for the module.
5. The share of the module goes back to the arena.
6. The backend destroys the instance and the image, and a barrier follows.

In step 1, each query gives the rows of that time, also if Bridge stopped it before.
Step 3 removes each component of `BRIDGE_ON_DESTROY_KEEP` that no other loaded module declares, also from each husk.
Thus `shutdown` releases what the module keeps in them: `docs/extern/bridge_abi.h.md`, *bridge_on_destroy*.

The result is 0 if the module was loaded. Else the result is 1, with a record.
An observer of another module can stop the world at the last barrier. The result is 0 then too: *How a host learns of a stop*.
From the sink, the result is 1, with no record.
`docs/extern/bridge_abi.h.md`, *bridge_on_unload* tells which components stay, and what becomes of the entities of a component that goes.

## bridge_reload

`bridge_reload` replaces the instances of a list of loaded modules as one, and keeps their storage.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `artifacts` | The new modules. Each identity without the version names a loaded module. |
| `count` | How many modules the list holds. A reload of one module is a list of one. |

1. Bridge checks each config as a load does. Each module must allow `hot_reload`, and stay on its backend.
2. The share of the arena of each module grows to the new `persistent`, if it is smaller. An image can bring a share that is larger, and that share stays.
3. If changes wait, Bridge runs a barrier for them: *Changes that wait at a reload*.
4. The systems of each old instance stand aside.
5. The backend makes a new image, a new instance and a new private memory for each.
6. Bridge calls `reload` of each new instance under `reload_timeout`. It declares and registers as `init` did.
7. Bridge checks the schedule once. Then it tries to move the rows of each changed component, all or none. The try changes nothing.
8. Bridge calls `shutdown` of each old instance, applies what it queued to the components of before, and destroys the instance.
9. Bridge moves the rows, and the new instances take their place at one barrier.

Without `BACKEND_SIDE_BY_SIDE`, step 8 comes before step 5. The result is the same on each backend.
What a `shutdown` queues always names the components of before, and its values move with the rows.

The observers of the modules outside the list hear each change of a `shutdown`, at the barrier of step 9.
No new instance hears one, neither then nor later. It finds what the shutdown left by its queries, and not by an event.

A type that only modules of the list declare may change, and its rows move once.
A type that another loaded module declares may not change, and the record names that module.

The new instances start in the order in which the modules were loaded, whatever the order of the list. So the order of the list changes nothing.
But a module that only found a type starts after the modules of the list that declared it. So does a module whose type has a field, at any depth, of a type that it does not declare.
If each module that is left waits, the first one of them that was loaded starts.

A type cannot change if a new instance that started before holds it with the old layout. The record names that module.
An example is a module that was loaded first, and whose new version is the first one that finds the type, in its `reload`.

A list of more than one needs every module on a backend with `BACKEND_SIDE_BY_SIDE`.
Bridge refuses such a list, and names the module: `a group needs every module on a backend that reloads side by side`.
It refuses a list that names one module twice: `the group names it twice`.
A single module without `BACKEND_SIDE_BY_SIDE` reloads alone: Bridge shuts its old instance down before the new one starts.
A failure before step 8 costs no old instance. So only with `BACKEND_SIDE_BY_SIDE` can a refused reload keep it.

The old and the new instance take entity ids and bytes of the persistent arena from one supply.
Each id and each byte goes to one instance only.
The changes of the `shutdown` of the old instance apply before those of the `reload` of the new one.
An id that the new instance took is held until then, so the old instance cannot change it.

The result is 0 if every new instance is in place. A stop at the last barrier does not change it: *How a host learns of a stop*.

Else the result is 1, and nothing of the list changes but what step 3 applied. The free ids stay too.
An id that a refused `reload` spawned names no entity, and the old instance can spawn the same id. Do not keep it.
What a refused `reload` wrote over bytes that the old instance had allocated stays written, as the two share them.
If the old instances stay and no change waited, `bridge_checksum` is the same as before the call, but for those bytes.

A refused rebuild records `no module of the group is reloaded: <reason>`. For a list of no module, the reason is `the group is empty`.
From the sink, the result is 1, with no record.

A reload keeps the components, their rows and the entities. Bridge does not write the settings again.

A husk stays through a reload. The new instance finds its husks with a query of its components of `BRIDGE_ON_DESTROY_KEEP`.
A component that a new instance does not declare goes, as at an unload.
A new instance runs under the new config, but `persistent` can grow and not shrink.
If a new config states fewer `spawns`, the module keeps that many ready ids. Bridge takes the others back at the next barrier.

When a reload fails, Bridge calls `shutdown` of each new instance whose `reload` gave 0, before it destroys that instance.
With `BACKEND_SIDE_BY_SIDE`, a reload that fails keeps the old instance running, as it was. There is 1 exception, and it follows.
Without it, a single reload that fails stops the module, and keeps what it declared. A later reload brings it back.

The exception is a change that the `shutdown` itself queues, and that makes the move of the rows impossible:

- It gives a second entity a component that becomes a singleton, or it gives any entity one that becomes a message.
- It gives the first row to a component that loses a field, and the config does not accept that loss.
- It takes the last room that the move needs.

The old instance is gone then. So each module of the list stops, as without `BACKEND_SIDE_BY_SIDE`.
No row and no value is lost: each component of before stays, with its rows as they are after the `shutdown`. The world goes on.
What the failed `reload` took with `alloc` goes back, unless the `shutdown` took bytes too. Those lie after it, so then both stay used.

The record begins its reason with `after the changes of its shutdown`, and it names the component or the budget.
A later reload with a layout that fits brings the modules back.
To prevent this, do not change a component in the `shutdown` if a later version can lay it out in another way.

Bridge finds each other cause before the `shutdown`, and then the old instance runs on.

What the `shutdown` of a stopped module changed stays. A barrier follows, so the observers of the other modules hear those changes.
They run also if this failure just stopped the world. One that fails can stop its module, or the world.

### Changes that wait at a reload

Between 2 phases, only a change that an observer queued at the last barrier waits: *Observer passes*.
A reload runs the barrier of such changes first, as `bridge_run_phase` does after the systems of a phase.
The observers hear them, also those of the old instances. So no event is lost at a reload.

If the reload is then refused, these changes stay done. The world is as after a phase with no system.
A list that names no loaded module, or a config that Bridge refuses, is refused before that. Then nothing changes.
Such a config also states less `persistent` than before, or more than there is room for.

The observers of this barrier can queue changes again, and use up its `observer_passes`. Then the reload is refused, and the old instances run on.
Reload again: each call runs the next barrier of the chain. A chain that ends lets the reload in.
Observers that queue at each barrier for ever keep it out. Stop them with a setting or with an unload.

An observer that fails in this barrier can stop the world. Then the reload is refused as each call on a stopped world.

## bridge_list_modules

`bridge_list_modules` tells which modules are loaded, and whether each one runs.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of loaded modules. Bridge fills at most `max` items, in the order that the modules loaded.
The result is -1 if another thread calls while a call of the world runs: *The library*.
A host gets the state of a module only from this function, since the log can drop a line.
A module that Bridge stopped long after its load shows as `BRIDGE_STOPPED`.

## bridge_profile

`bridge_profile` tells the time of each system and observer. The deployment turns it on with `profile` of `bridge_config_t`, at `BRIDGE_TRUE`.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of systems and observers. Bridge fills at most `max` items, in the order that they registered.
The result is -1 if another thread calls while a call of the world runs: *The library*.
Bridge times a run only while `profile` is on, at the cost of two clock reads for each run: *The clock*.
The time and the count stay 0 while `profile` is off. A pull never resets a count.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Metrics from the members of components, as `FLECS_METRICS` | A host reads a column with `bridge_read_column` and makes its own metrics: Minimal, Extensible. | - |
| Alerts from queries, as `FLECS_ALERTS` | A host runs `bridge_match` and raises its own alerts: Minimal, Extensible. | - |
| The profiler of the script IR of flecs | Bridge has no script. | Bridge gets a script. |
| The place in the source of each spawn and change, as `track_location` of Bevy | The module ABI states no place in the source: Fast, Minimal. | The module ABI states a place in the source for each call. |
| A stat category, as Mass gives one | A category of stats is a part of the host: Modular. | - |

## bridge_trace_t

`bridge_trace_t` is one step of a run of a system or an observer, or of a barrier, as the function of `bridge_set_trace` gets it.

| Field | Content |
| --- | --- |
| `name` | The name of the system or observer, as `module:name`, as in `bridge_profile_row_t`. For a barrier, `barrier`. |
| `name_len` | How many bytes `name` has, with no zero after them. |
| `step` | `BRIDGE_TRACE_BEGIN` just before the call into the module, and `BRIDGE_TRACE_END` just after it. For a barrier, just before it applies the queues, and just after Bridge counts it. |
| `observer` | 1 for an observer, 0 for a system or a barrier. |
| `barrier` | 1 for a barrier, 0 for a run. |
| `pad` | 1 byte of padding. |

The name stays good until its module unloads or reloads. So a host can make one span of its profiler for each name, and reuse it.
The name `barrier` stays good for the life of the library. It has no colon, so no system or observer has it.

## bridge_set_trace

`bridge_set_trace` sets the function that hears each run of a system or an observer, and each barrier: `bridge_trace_fn_t`, with `ud`.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `fn` | The function, or null to hear no more runs. |
| `ud` | What `fn` gets as its first argument. Bridge keeps it only while `fn` is set. |

Bridge calls `fn` twice for each run: a begin, then an end, on the thread that runs it.
Systems run on each worker of the pool at once, so `fn` must bear calls from several threads at once.
A host maps the two steps to its profiler, for example a span of Unreal Insights or of Tracy.

`fn` calls no function of the world, and no function that only reads, such as `bridge_profile`.
The call that runs `fn` has not returned, and other threads can write the counters: *The library*.
Bridge does not refuse such a call on each thread, so its result means nothing.

Bridge calls `fn` twice for each barrier too, on the thread that called the world.
Each barrier shows: the one after a phase, the two around an exclusive system, and the one of `bridge_write`, load, unload or reload.
Each observer pass is a barrier of its own, so the count of barrier spans matches `barriers` of the module header.
The observers that a barrier runs show their spans inside the span of that barrier.
The apply at the call of an exclusive system falls inside the span of that system, and shows no barrier.
A host built on v0.15.0 sees a balanced pair named `barrier`, as for a system.

A system that does not run gets no call: an idle one, one that is off, or an observer that heard nothing.
Bridge reads no clock for the trace. With no function set, a run or a barrier costs one test of a pointer.
The calls change no result, so a trace never changes what a world does.

The result is 0. It is 1 for a null world, from the sink, or from another thread while a call of the world runs: *The library*.
Call it between two phases, as `bridge_set_order`.

A backend needs nothing for the trace. A host draws each pair as a span of its profiler, and a barrier as a span named `barrier`.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| New values of `step` for a barrier | A host built on v0.15.0 that takes each step but a begin as an end would lose its pairs: Future-proof. | A major version of the host ABI, which may change the steps. |
| The name `barrier` with no field | A host would tell a barrier from a run only by its name: Explicit. | None: the field gives each thing that the name gives. |
| A span for each apply in the call of an exclusive system | It is the work of the system, and the span of the system covers it: Minimal. | A profile in which that apply costs more than the host can find in the span of the system. |
| A file and a line with each span, as flecs gives them | A module states no place in its source for a system, and the full name finds it: Minimal. | The module ABI states a place in the source for each system. |
| The queries and the chunks of a run, as the trace channel of Mass shows them | Bridge sees the call into a module, not its walk. A module traces its walk with the profiler of its backend: Modular. | A host must see each table that a system walks. |

## validate

`validate` of `bridge_config_t` at `BRIDGE_TRUE` turns on a check of the columns.
A backend refuses a write in place that the terms of the running system do not state: `docs/extern/bridge_abi.h.md`, *Access*.
A native module can still write raw memory past its SDK, and the check finds that write for each backend.

With `validate` on, Bridge hashes each column after each system runs, and compares it to the hash before.
A column that changed whose type the system holds no write term for draws a warning: `system '<system>' wrote a column that it did not declare to write`.
Bridge runs the systems one at a time while `validate` is on, so the warning names the one system, and not a set.

The hashes take 8 bytes for each table id and each type, and Bridge takes them only while `validate` is on.
It hashes the cells of each direct-indexed type and each singleton too, and warns the same way.
The hash of a toggle column takes its bits too, so a bit that a system turns with no write term draws the warning.
A host toggle edit, an attach and each apply of a barrier set the new hashes, and warn nobody.
The check covers the columns and those cells, and not the entity index or the strings. It finds a stray write, not a fault that only a race brings.

## track_changes

`track_changes` of `bridge_config_t` at `BRIDGE_TRUE` lets a system walk only the tables whose columns changed.
Bridge then keeps a `uint32_t` for each table id and each type: the tick of the world at the last change of the column.
Each table also keeps the tick of the last change of its rows, for `bridge_read_changes`.
At `BRIDGE_FALSE` Bridge takes none of that memory, and refuses each term of `BRIDGE_CHANGED`.
What marks a column, and what a filtered query slot holds: `docs/extern/bridge_abi.h.md`, *Changed columns*.

## bridge_usage

`bridge_usage` tells how much of the budget the world uses now, and the most it has used.
With the time of a frame, which the host takes itself, it gives what `bevy_diagnostic` gives: the frame time and the count of entities.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `used` | A `bridge_budget_t` that Bridge fills with the use now, or null. |
| `most` | A `bridge_budget_t` that Bridge fills with the high-water, or null. |

Each field holds the same key as in `bridge_budget_t`, a count or bytes, so a host reads it beside the budget it gave.
The use now covers every key: the counts, the arena and column bytes, and the two kinds of slot measured against their caps.
A tier that is off reads 0. `terms` is the most terms that one system has, since the budget bounds terms per system.

The high-water holds for the entities, tables, arena bytes, column bytes, heap and messages, which rise and fall while a world runs.
With ranges, the high-water of the entities starts at the end of the last range, less 1.
The high-water of the arena bytes is the end of the highest share, with the gaps before it: `[budget] persistent` must be at least that.
It is the most that was taken, also by a load or a reload that was then refused and gave it back.

`columns` and `heap` are ends too, in both structs: the end of the last block, with the free ranges before it. So neither is the sum of the blocks, and a host cannot take the free bytes from it.
For the other keys `most` equals `used`: a host adds and drops them itself, and Bridge keeps no mark of its own.
If another thread runs a call of the world, this one changes nothing and gives -1: *The library*.

## bridge_module_usage

`bridge_module_usage` tells what each loaded module uses of the four keys that one module owns, and of its span region.
A deployment compares `spans_peak` with `spans` to correct `spans` of a module: *The private memory*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of loaded modules. Bridge writes one row per module, up to `max` of them, in load order.
A module owns its systems, its observers, the arena bytes it reserved, and the entity ids it holds. The shared keys appear in no row.
A call from a second thread, while the world is busy with a call, gives -1 and writes nothing: *The library*.

## bridge_run_phase

`bridge_run_phase` runs one phase and the barriers after it.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `name` | The name of a phase of the deployment. |

1. The systems of the phase run. Systems of different modules run at the same time, if they do not conflict.
2. At the barrier, Bridge applies the queued changes in the order of the calls, and writes the spans.
3. The observers of what changed run. What they queue applies at the next barrier.
4. Bridge counts the failures, and gives the lines of the logs to the sink.
5. If the observers queued a change, and fewer than `observer_passes` barriers ran, steps 2 to 4 run again.

The systems and the observers of one module run one after another, and each one from its start to its return.
The slices of a split system are the exception. Each slice has an instance of its own, and the slices of one system overlap in time: `docs/extern/bridge_abi.h.md`, *A split system*.
An exclusive system runs alone in step 1, with steps 2 to 5 right before it and right after it: `docs/extern/bridge_abi.h.md`, *add_system*.
In its call, each change applies at once, and its observers run at the barrier after it: `docs/extern/bridge_abi.h.md`, *An apply*.

The result is 0 if the phase ran. A system that failed is a record, and does not change the result.
A barrier of the phase that stops the world does not change it either: *How a host learns of a stop*.

The result is 2 if the phase ran and a system or an observer gave `BRIDGE_END`: `docs/extern/bridge_abi.h.md`, *BRIDGE_END*.
The result is 3 if the phase ran and a system gave `BRIDGE_AGAIN`: `docs/extern/bridge_abi.h.md`, *BRIDGE_AGAIN*.
If one run gives both, the result is 3, and Bridge keeps the end. The next call that runs a phase gives 2 if no system asks again.
Thus no request is lost: the steps of the round end first, and then the end comes.

An observer that gives `BRIDGE_END` at the barrier of `bridge_load`, `bridge_unload` or `bridge_reload` makes the next call that runs a phase give 2.
The result is 1, with a record, if Bridge refuses the call: *A call refused*.
From the sink, the result is 1, with no record.

A system sees the same entities, tables and rows for the whole of a phase. An entity that a phase makes is visible in the next phase.
A value that a system writes in place is there at once. A system that runs after it in the phase reads it, since Bridge copies no column.
A host can call a phase more often than another, for example a phase of physics at a fixed rate.
Bridge does not know if a host forgets a phase.

A phase with no work takes 0.1 to 0.2 us while the caches are warm.
A probe timed two modules and an idle phase. No case keeps it: a measure of time is no result, by Deterministic.
After 64 MiB of other memory work, the same phase took 3.5 us at best, and 7.6 us as the median.
Thus a host that sees some 3 us at the first phase of its frame pays for cold caches after its own work.

## bridge_set_order

`bridge_set_order` replaces the whole `[order]` set of a running world between two phases.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `pairs` | The order pairs, the whole new set: `bridge_order_t`. |
| `count` | How many pairs there are. |

The pairs are the whole set, not an addition. They are the `[order]` of `bridge_create`, stated again.
Bridge builds the order and the schedule again from the whole set.

The call is all or nothing. A new set can make a cycle, leave two loaded systems in conflict with no order, or name a pair of two phases. Each of these refuses the call. The old set stays, and so does the schedule.

The result is 0 if the new set took. The result is 1, with a record, if Bridge refuses it. From the sink, the result is 1 with no record.

A refusal of the new pairs writes a record of *The deployment*. A refusal of the rebuilt schedule writes `[order] is unchanged: <reason>`, where `<reason>` is a reason of *A load that failed* for the order.

Call it between two phases, as a load. Out of memory refuses the call and keeps the old set.

## Reading the world

A tool of the host reads the world between two phases: a save, an inspector or the net.
It reads the same types that a module reads, the rows of each table, and the cells that no table keeps.
The tools live in the host, not in a module: a module sees only its own slots, and runs only in a phase.

Each function of this part reads, and changes nothing. It writes no record.
There are 3 exceptions. `bridge_apply_image` and `bridge_seed_image` change the world, and each writes a record when it refuses an image.
`bridge_take_delta` writes a record when the world does not track changes.
Each function gives -1 if another thread holds a call of the world, and from the sink, where a barrier can be in progress.

A host names a type by its place in the list of `describe`, sorted by the bytes of the names.
`bridge_count_types` gives the length of the list. A load, an unload and a reload change the list, and so each index.

A pointer that a read gives points into the shared memory, with no copy.
It is good until the next call that changes the world: a load, an unload, a reload, a phase or a write.
Do not write through it: the bytes belong to the modules.

The order of each read is stated, so two runs that did the same work read the same rows in the same order.
Tables come by id, and the types of a table by index. Rows come in their order in the table, and cells by entity index.
An entity id is a 64-bit id with its generation, as a module sees it: `docs/extern/bridge_abi.h.md`, *spawn*.

## bridge_buffer_t

`bridge_buffer_t` is a room of the host that Bridge writes into.

| Field | Content |
| --- | --- |
| `at` | The first byte of the room. |
| `len` | How many bytes the room has. |

## bridge_describe

`bridge_describe` writes the description of a type of the world into a buffer of the host.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `name` | The name of the type, with its namespace, ended by a zero. Null to find it by `index`. |
| `index` | Which type of the list, from 0. Bridge reads it only when `name` is null. |
| `out` | The buffer. |

The description has the layout of `describe`: `docs/extern/bridge_abi.h.md`, *describe*.
Each offset in it counts from the first byte of the buffer, and not from the private memory of a module.

`bridge_describe` gives how many bytes the description takes, and writes it only if `len` of `out` holds it.
So a host calls once with a `len` of 0 to learn that size, and again with the room.
It gives 0 when no type matches, and -1 if the call cannot read: *Reading the world*. It also gives -1 for a description of more than 4294967295 bytes, as its places have 32 bits.

## bridge_count_types

`bridge_count_types` gives how many types the list of the world holds, with `w` the world.
An index of a type is below this number. The result is -1 if the call cannot read.

## bridge_table_row_t

`bridge_table_row_t` is one table, as `bridge_list_tables` tells it.

| Field | Content |
| --- | --- |
| `table` | The id of the table. |
| `rows` | How many rows the table holds: 1 or more, or 0 for a kept table. |
| `ids` | The entity id of each row, in the order of the rows: `rows` items. Null for a kept table. |
| `kept` | 1 for an empty table that storage keeps: *The empty tables*. Else 0. |
| `pad` | Zeros. |

## bridge_list_tables

`bridge_list_tables` tells each table that holds a row, and each empty table that storage keeps.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of tables that show. Bridge fills at most `max` items, by id.
A kept table shows with `kept` 1 and 0 rows, so a host sees its state before storage frees it.
An empty table that storage frees does not show, nor does the table that a sparse set keeps its values in.
The result is -1 if the call cannot read.

## bridge_table_types

`bridge_table_types` tells which types a table holds.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `table` | The id of the table, from `bridge_list_tables`. |
| `out` | An array of `max` indices of types, or null. |
| `max` | How many items `out` holds. |

The result is the number of types of the table. Bridge fills at most `max` indices, from the lowest.
It holds each type that the table keeps: a component, a tag and a toggle, and no sparse set.
The result is -1 for a table that does not show in `bridge_list_tables`, or if the call cannot read.

## bridge_column_t

`bridge_column_t` is what `bridge_read_column` tells of a column.

| Field | Content |
| --- | --- |
| `base` | The value of row 0. Row `i` is at `base` plus `i` times `stride`. Null for a tag, which has no bytes. |
| `bits` | For a toggle, the bits of its rows: bit `i % 64` of word `i / 64` is on when the toggle of row `i` is on. Else null. |
| `stride` | The size of the type in bytes. 0 for a tag. |
| `rows` | How many rows the table holds. |

## bridge_read_column

`bridge_read_column` gives where one type of a table keeps its values.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `table` | The id of the table. |
| `type` | The index of the type. |
| `out` | Where Bridge writes the column. |

The result is 1 with the column, and 0 if the table does not hold the type.
A kept table has no columns. Each type that it carries gives 0 rows, on the empty column of `docs/extern/bridge_abi.h.md`.
Its `base` is at `BRIDGE_EMPTY_COLUMN`, and its `bits` at offset 0 of the shared memory, in the reserved bytes, as a module finds them.
It is -1 for an index past the list, a null `out`, or a call that cannot read.

## bridge_cell_t

`bridge_cell_t` is the value of one entity for a type kept out of the tables, as `bridge_read_cells` tells it.

| Field | Content |
| --- | --- |
| `id` | The entity id. A singleton has the id 0. |
| `value` | The value, in the shared memory. A tag has no bytes, and its value is no byte to read. |

## bridge_read_cells

`bridge_read_cells` tells each value of a type that storage keeps outside the tables: `docs/extern/bridge_abi.h.md`, *Storage layouts*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `type` | The index of the type. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of entities that hold the type. Bridge fills at most `max` items, by entity index.
A singleton gives 1 once a module set it, and 0 before.
The result is -1 for an index past the list, or for a call that cannot read.
It is -1 too for a type of the tables, which `bridge_read_column` reads, and for a message.

## BRIDGE_READ_OFF

`BRIDGE_READ_OFF` is 2: a result of `bridge_read_value` for a toggle that the entity holds and that is off.

## BRIDGE_READ_DEAD

`BRIDGE_READ_DEAD` is 3: a result of `bridge_read_value` for an id that is not alive. Bridge copies no byte.
A selection can die between two reads, so this result is an event of the run, and not a fault of the call.

## bridge_read_value

`bridge_read_value` copies the value of one type of one entity, named by its id, into a buffer of the host.
A tool reads one entity with it, as an inspector reads its selection.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `id` | The entity id. 0 names a singleton. |
| `type` | The index of the type. |
| `out` | The buffer that Bridge copies the value into. A null `at` copies nothing, and the result still tells the state. |

The result is 1 when the entity holds the type, with the value copied, and 0 when the live entity lacks it.
It is `BRIDGE_READ_OFF`, 2, with the value copied, for a toggle that is off.
A tag copies no byte, and gives 1 or 0 as a value does. A singleton gives 1 once a module set it, and 0 before.
It is `BRIDGE_READ_DEAD`, 3, with no byte copied, for an id other than 0 that no entity has.
Such an id was destroyed, is of an old generation, or was never handed out.

The result is -1 only for a wrong call: an index past the list, or a type of `BRIDGE_MESSAGE`.
It is -1 too for an id other than 0 of a singleton, and for the id 0 of another type.
It is -1, with no byte written, for a `len` below the size of the type. Bridge checks the size first.
So a short buffer gives -1 for a dead id too.
It is -1 too for a call that cannot read.

The host owns the copy, so it stays good across a write.

## bridge_read_list

`bridge_read_list` gives the items of a list, or the bytes of a string, of one entity.
The row keeps no `at`, so the host names the list, and Bridge finds its items from the cell: `docs/extern/bridge_abi.h.md`, *The cells of a list*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `ref` | A `bridge_list_ref_t`: `id`, the entity, 0 for a singleton. `type`, the index of the type in the list of `bridge_describe`. `field`, the offset of its head in the type. |
| `items` | Where Bridge writes a pointer to the first item, in the row or in the heap. |
| `room` | Where Bridge writes how many items fit where they are, or null. A description gives only `N`, the room in the row. |

The result is how many items the list holds, bounded by their room, with the pointer and the room.
A result of -1 leaves `items` and `room` as they were.
It is -1 for a null `items`, or a type past the list. It is -1 too for an entity without the type, a field that is no list, or a call that cannot read.
A string has no zero at its end. A module wrote the bytes, so a host checks them as it checks any input.

## bridge_read_messages

`bridge_read_messages` copies the values of the messages of one type, from the batch of the last call: *The messages*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `type` | The index of a type of `BRIDGE_MESSAGE`, in the list of `bridge_describe`. |
| `out` | Where Bridge copies the values, one after another, in the order of the sends. Or null. |
| `len` | How many bytes `out` holds. |

The result is how many messages of the type the batch holds. Bridge copies as many values as fit in `len`.
So a host with too small a room calls again with the result times the size of the type.
The result is -1 for an index past the list, for a type of no message, or for a call that cannot read.
A value holds no list and no string, so a host reads it with no other call.

## bridge_read_tick

`bridge_read_tick` gives the tick of the world now, with `w` the world: *track_changes*.
Each barrier that changes a column stamps it with this tick, and then the tick grows by 1.
A host keeps the tick before its work, and later asks `bridge_read_changes` what changed since.
The result is -1 if the call cannot read: *Reading the world*.

## BRIDGE_CHANGED_ROWS

`BRIDGE_CHANGED_ROWS`, `UINT32_MAX`, is the `type` of an item that tells that the rows of a table changed.

## bridge_changed_t

`bridge_changed_t` is one item of what `bridge_read_changes` lists.

| Field | Content |
| --- | --- |
| `table` | The id of the table, as `bridge_list_tables` gives it. 0 for a type that storage keeps out of the tables. |
| `type` | The index of the type, in the list of `bridge_describe`. Or `BRIDGE_CHANGED_ROWS` for the rows of the table. |

## bridge_read_changes

`bridge_read_changes` lists what changed at or after a tick, so a tool reads only those columns.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `since` | A tick that `bridge_read_tick` gave. |
| `out` | Where Bridge writes the items. Or null. |
| `max` | How many items `out` holds. |

It first lists the types kept out of the tables, with the table 0, by index.
Singletons and direct-indexed types come at each call, since no stamp marks their cells. A sparse set comes when its column or its rows changed.
A message type never comes: `bridge_read_messages` reads the messages.
Then it lists each table by id. A table whose rows changed comes with `BRIDGE_CHANGED_ROWS` first, then each of its types whose column changed.

A spawn, a move, a destroy and a detach change the rows of a table. After a destroy, the last row takes the place of the gone row.
A table that lost its last row since is listed with its rows, so a tool knows that it is gone.
The ticks compare as the change ticks do, so the list holds across the wrap of 32 bits.
It can name more than what changed if `since` is more than 1073741824 ticks old.

If `since` is more than 2147483648 ticks old, the list can lack a change, since a tick is a count of 32 bits. Then a host reads each table.

The result is how many items there are, and Bridge writes as many as fit in `max`. So a host with too small a room calls again.
The result is -1 while `track_changes` is off, or if the call cannot read.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A journal of each operation in a ring, as the journaling of Unity | A record of each operation costs each round: Fast. A host reads the changed rows here, and the steps with the trace. | A host must replay each operation of a round. |
| A capture of each change of a frame, with its values | A module that needs each change observes it and sends it as a message. The host reads it with `bridge_read_messages`: Minimal. | The net needs a capture that a module cannot give. |

## bridge_take_image

`bridge_take_image` writes an image of the world into a buffer of the host.
An image holds the whole state of the world in use, with no pointer. Equal states give equal bytes.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | The buffer. A null `at` asks only the size. |

The result is the length of the image. Bridge writes it only when `len` of `out` holds it all, and else writes nothing.
So a host asks the size with a null buffer, then takes the image into a buffer of that size.

The take changes nothing in the world. Bridge allocates nothing for the image.
With `track_changes`, a take first brings the marks of the rows up to date: *bridge_take_delta*.
The result is -1 if the call cannot read, or after the world stopped, or if Bridge has no memory for the marks.

The image starts with the magic `BRIDGIMG`, its version, its kind and the tick. Then come the count of its sections, its length and the hash of its shape.
The shape is the modules in load order, the types by storage id, the systems in any order, the budget and the knobs.
It is also the phases, and the names and the pairs of `[order]`.
Only a world of the same version and the same shape can take the image back: *bridge_apply_image*.

An image holds no private memory of a module. A module that keeps state in its own memory or in a global breaks a rollback.
Keep such state in the world.
An image is not a save format. A save that must last across versions of Bridge uses the save part of Bridge-Host, which names each field.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A state that the host builds from the reads, and writes back with `bridge_write` and `bridge_spawn_at` | The free list, the row order, the spawn blocks and the ticks would not come back, so the runs after it differ: Deterministic. | None. |
| An image by entity and type name, as `snapshot` of EnTT and `DynamicWorld` of Bevy | The rows and the ids come back in another order, and each value goes through a description: Deterministic, Fast. | An image must move across versions of Bridge. The save part of Bridge-Host already does that. |
| A copy of each memory of the world, at its full budget | It copies the budget, not the use. Its host pointers and unused bytes differ between machines: Scalable, Deterministic. | A host needs only a restore in one process, and the take of an image shows as its cost. |
| Pages copied on write, through the protection of the pages | It depends on the platform and on addresses, and the first write of each page faults: Portable, Deterministic. | A platform where the protection of the pages is cheap and stated, and a checksum that does not need the bytes. |

## bridge_take_delta

`bridge_take_delta` writes a delta image into a buffer of the host.
A delta holds what changed at or after a tick, so a peer that holds the image of that tick gets the state of now.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `since` | The tick of the image that the delta follows, as `bridge_read_tick` gave it then. |
| `out` | The buffer. A null `at` asks only the size. |

The buffer works as for *bridge_take_image*: the result is the length, and Bridge writes only a delta that fits.
A delta needs `track_changes`. Without it, the result is -1 with an error line.
The result is -1 too if the call cannot read, or after the world stopped.

A delta holds only the rows that changed since `since`, of each table and of each column.
So its bytes grow with the changed rows, not with the rows of a table.
A table that the image of `since` may not hold comes whole.

Of the index, it holds only the pages of 64 entries with a change. It holds the cells, the heap and the shares only where they changed.
For a tick that is more than 2^30 ticks back, a delta can hold more rows. It is good then too.
A delta that starts more than 2^31 ticks back is refused where a world takes it, since a tick is a count of 32 bits.

To find the rows, Bridge keeps marks: the tables as they were at the last take, with a tick for each row.
Each take brings them up to date, and compares only the tables with a new stamp of `track_changes`.
So a delta after a take holds no write to a row or to a cell that no term of a system allowed.
The marks take about the memory of the tables once more. They exist only after the first take, and an apply of an image drops them.

A delta can hold a write that no term allowed in 2 cases. A singleton has no mark, so each delta holds its value.
After an apply of an older image, the stamps of later ticks stay until the world is past them.

A host takes a delta since the tick of an image or a delta that it took.
Bridge keeps no state of a peer. The net part of the host picks `since`, such as the last tick that a peer acked, as the ghost snapshots of Unity Netcode do.
Since another tick, a row can be missing, and the checksum then refuses the apply.

A delta also states the checksum of the world at the take. An apply refuses a delta that would give another state.
So a write that no term allowed makes the next delta refused, never a silent difference.

`bridge_take_delta` writes this record when the world does not track changes:

- `the delta is refused: it needs track_changes`

`bridge_take_image` and `bridge_take_delta` write this record when Bridge has no memory for the marks of the rows:

- `the take is refused: there is no memory for the marks of the rows`

## bridge_checksum

`bridge_checksum` writes into `out` the checksum of the state of the world, with `w` the world.
It is the FNV-1a hash of 64 bits of the image that `bridge_take_image` would give now, without its header of 40 bytes.
It needs no buffer, so a host compares the state of peers at each tick for the cost of one pass.
The result is 0, or -1 with a null `out`, if the call cannot read, or after the world stopped.

## bridge_apply_image

`bridge_apply_image` sets the world to the state that an image holds, between two phases.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `at` | The image, as `bridge_take_image` or `bridge_take_delta` gives it. |
| `len` | The length of the image in bytes. |

Bridge reads the image as bytes that it cannot trust, and checks all of it before the first write.
It checks each count, offset and length against the image and against `[budget]`, in 64 bits.
It checks the order of the sections, the place of each part, and the hash of the shape.
After the write, it checks that the tables, the index and the shared memory agree.

The result is 0 when the world holds the state of the image. Then its checksum equals the checksum of the image, if each system has the terms of the image: *Other terms*.
The result is 1 when Bridge refuses the image, with an error line that tells the reason. Then the world keeps its state.
The result is -1 with a null `at`, if the call cannot write, or after the world stopped.

The world must have the modules of the image in the same order, with their types at the same storage ids.
The systems can be in another order: the apply puts them in the order of the image.
The image holds the tables that each system matches in its world. For equal checksums, each system must have the terms that it has there.
With other terms, for example after a reload: *Other terms*.

A module of this world must declare each type that a husk of the image carries, with `BRIDGE_ON_DESTROY_KEEP`.
Else Bridge refuses the image, for example after a reload or a load of other code under the same identity.

A module can find a type in a phase, and then again in its `reload`. That `reload` gives the type a slot of its own.
So Bridge refuses an image from before that reload: the module cannot find the type 2 times.

An image does not hold the config of a module. If a module of this world states more `spawns`, the next barrier gives it the ids that lack.
If it states fewer, or a smaller `changes`, the image can have more ids or changes than the module has room for. Then Bridge refuses it.

A peer that joins a world gets the same storage ids with *bridge_seed_image*.
An apply never maps the ids of an image to other ids. The layout of a block and the fold walk the types in id order, so other ids give other runs.

An apply runs no observer, counts no barrier and stamps no column. The world takes the ticks and the count of barriers of the image.

A delta applies only to the state of the image that it follows.
So the last change of the world must be the apply of that image, or of a delta that led to it.
Bridge checks the tick of that image, and compares a hash of the world now with the hash after that apply.
The delta must be taken after that tick, so each delta moves the tick of the world forward.
It then joins the delta with the state of the world. It applies the result as a full image only if its hash equals the stated checksum.

After a refusal, apply a full image, then the deltas that follow it.

A delta taken at its own `since` is refused, so a delta needs at least one tick.
A host that changes the state by a host call, for example `bridge_set_system`, and must send it in that tick sends a full image. Else it waits for the delta of the next frame.
A host that runs a frame between two takes never meets this rule.

`bridge_apply_image` writes this record when it refuses the image:

- `the image is refused: <reason>`

The reason tells the first check that failed.
When a type of the image differs from the types of the world, the reason names the first one, by the ids of the image.
It is one of these:

- `type '<type>' is at id <id> in the image and at id <id> in this world`
- `type '<type>' is <bytes> bytes in the image and <bytes> bytes in this world`
- `type '<type>' has other fields or another storage in the image`
- `type '<type>' of the image is not in this world`
- `type '<type>' has another place among the types of its storage in the image`

With `track_changes` and a sparse set, an image of a build before v0.19.0 has this reason:

- `an older build made it, which kept no stamp of the sparse sets`

For a delta, the reason can also be one of these:

- `the delta was not taken after the tick that it starts from`
- `the world did not apply the image that the delta follows`
- `the world changed after the image that the delta follows`
- `the join differs from the state that the delta states`
- `a column of the delta names no type`
- `there is no memory for the image of the delta`

*An image refused* gives each other reason.

### Other terms

A system can have other terms than in the world of the image, for example when a host goes back over a reload.
Then Bridge refuses the image, or takes it. If it takes it, the result is 0, and the world holds the state for its own terms.
The checksum of the world can then differ from the checksum of the image, so a host must not compare the two.
After a delta that such a world took, it can refuse the next one. Then apply a full image.

## bridge_seed_image

`bridge_seed_image` reads the manifest of an image into a world before its first load, with the parameters of *bridge_apply_image*.
A storage id depends on the history of a world: a reload or an unload changes the ids that later types get.
After a seed, each type that a module declares takes the storage id and the slot that the image gives to its name.
So a peer that joins seeds the world, then loads its modules as the image lists them, and applies the image.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Storage ids in the order of the names, the same in each world | Each declare would then move each table to its new layout: Fast. | A case where the seed cannot give the ids back. |

A type that the image does not name, or whose id is taken, gets the first free id, and the apply refuses the image.
The result is 0 when the world holds the seed. It is 1 with an error line if a module is loaded or the image is refused.
A refused image leaves the seed that the world holds as it was.
The result is -1 with a null `at`, if the call cannot write, or after the world stopped.

`bridge_seed_image` writes this record when it refuses the image:

- `the seed is refused: <reason>`

The reason is `a seed needs a world with no modules`, or the first check of the image that failed.

## Listing what runs

A tool of the host lists the systems and the observers of the world: a profiler, an inspector, or a check of the deployment.
Each function of this part reads as *Reading the world* does, and gives -1 when the call cannot read.
A system is named by its place in the list, which holds the systems and the observers in the order of their load.
A load, an unload and a reload change the list, and so each place.

## bridge_system_row_t

`bridge_system_row_t` is one system or observer, as `bridge_list_systems` tells it.

| Field | Content |
| --- | --- |
| `identity` | The identity of the module that registered it. |
| `name` | Its name, as the module gave it. |
| `phase` | The name of its phase, as the deployment declares it. Null for an observer. |
| `events` | For an observer, the events it hears: a mask of `enum bridge_event`, `docs/extern/bridge_abi.h.md`. 0 for a system. |
| `terms` | How many terms its query has. |
| `level` | Its level in its phase. A level runs after each lower level, and its systems run in parallel. |
| `slices` | How many slices it runs in: the split of its module for a split system, else 1. |

The strings belong to Bridge, and stay good until the next call that changes the world.

## bridge_list_systems

`bridge_list_systems` tells each system and observer of the world.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of systems and observers. Bridge fills at most `max` items, in the order of the list.

## bridge_system_term_t

`bridge_system_term_t` is one term of the query of a system.

| Field | Content |
| --- | --- |
| `type` | The index of the type in the list of `bridge_describe`. |
| `access` | `BRIDGE_WRITE` when the system writes the type in place, else `BRIDGE_READ`. |
| `oper` | An item of `enum bridge_oper`: `docs/extern/bridge_abi.h.md`, *bridge_term_t*. |
| `pad` | 0. |

## bridge_system_terms

`bridge_system_terms` tells the terms of one system, in the order the module gave them.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `system` | The place of the system in the list of `bridge_list_systems`. |
| `out` | An array of `max` items, or null. |
| `max` | How many items `out` holds. |

The result is the number of terms. Bridge fills at most `max` items. It is -1 for a place past the list.

## bridge_system_after

`bridge_system_after` tells which systems one system runs after, as its `before` states them: `docs/extern/bridge_abi.h.md`, *add_system*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `system` | The place of the system in the list of `bridge_list_systems`. |
| `out` | An array of `max` places in the list, or null. |
| `max` | How many items `out` holds. |

The result is the number of those systems, which are all of the same module and kind. An observer runs after observers only. Bridge fills at most `max` places, from the lowest.
It is -1 for a place past the list. An order that `bridge_set_order` gives does not show here.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A read of the pairs of `bridge_set_order` | The host that calls `bridge_set_order` holds the pairs, and states them. Bridge gives the level of each system, and the before of its module. A read of the pairs is more API for a value that the host has: Minimal, Explicit. | A tool must read the order of a world whose host it cannot ask, for example an inspector that the host did not build. |

## Turning a system off

A tool of the host can stop a system or an observer for a while, and leave its module as it is.
A debugger stops one behavior and watches the world without it, for example.

An off system takes no turn in its phase. It gets no call, no step of the trace, and no count in `bridge_profile`.
Its place in the schedule stays: the level, what it runs after, and the conflicts that a load checked. An off exclusive system keeps the barriers around it.
So the other systems run as they run when it is on.

On again, a term of `BRIDGE_CHANGED` sees each change made since its last run, once: `docs/extern/bridge_abi.h.md`, *Changed columns*.
An off observer hears no event. An event that comes while it is off is lost.

A load starts each system on, and an unload drops its switch.
A reload keeps the switch by name: a new system is off when the old one of its name and kind was off.

## bridge_set_system

`bridge_set_system` turns one system or observer off or on.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `system` | The place of the system in the list of `bridge_list_systems`. |
| `on` | `true` to turn it on, `false` to turn it off. |

The result is 0 when the switch is set, even when it was already so.
A place past the list gives 1 and changes nothing. Its record reads `no system is at place <n>: the world lists <count>`.
It is 1 for a null world, from the sink, or from another thread while a call of the world runs: *The library*.
A pinned module refuses a call from a thread other than its own, with a record: *A call refused*.

The next phase that runs reads the new switch. Call it between two phases, as `bridge_set_order`.
A world that stopped takes the switch too, since the switch changes no row.

## bridge_system_on

`bridge_system_on` tells whether one system or observer is on.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `system` | The place of the system in the list of `bridge_list_systems`. |

The result is 1 when it is on, and 0 when it is off.
It is -1 for a place past the list, and for a call that cannot read: *Reading the world*.

## Matching a query

A tool of the host asks which entities pass some terms: an inspector that shows what a system walks, for example.
The match reads as *Reading the world* does, and changes nothing.
Bridge runs the terms, and not the host, so a host never copies the rules of a walk.
A match keeps nothing between calls: no handle, no cache and nothing to free. So a host that matches at each frame pays one test per term and row at each frame.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A cached query of the host | It costs work at each new table, also while no tool reads it. | A profile shows the repeated match of one query as a cost that matters. |
| A term of `BRIDGE_CHANGED` in a match of the host | A host query has no run before it to compare with. `bridge_read_changes` lists what changed since a tick: Explicit. | A host must see the changes since its own last match. The host would then keep a mark of its own. |
| A target term in a match of the host | `bridge_match_t` carries no field of a reference: Minimal. | An inspector must list what a system with a target term walks. `bridge_match_t` would then carry the fields. |

## bridge_match_t

`bridge_match_t` is a query of the host.

| Field | Content |
| --- | --- |
| `terms` | The terms, as `bridge_system_terms` gives them: *bridge_system_term_t*. |
| `count` | How many terms there are: 1 to `terms` of `[budget]`. |
| `pad` | Not read. |

`type` of a term is an index of the list. Bridge does not read `access` or `pad` of a term.
The operators that a match takes are `BRIDGE_AND`, `BRIDGE_NOT`, `BRIDGE_OPTIONAL` and `BRIDGE_OR`: `docs/extern/bridge_abi.h.md`, *bridge_term_t*.
The match refuses `BRIDGE_CHANGED`: a host query has no run before this one to compare with.
It refuses target terms too, since this struct carries no field of a reference.

## bridge_match

`bridge_match` gives the entities that a query matches.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `query` | The query. |
| `out` | An array of `max` entity ids, or null. |
| `max` | How many items `out` holds. |

The result is the number of matched entities. `out` gets at most `max` of them, first walked first.
It is -1 for a query that it refuses, with a record: *A match refused*. It is -1 too if the call cannot read.

A system with the same terms walks the same rows: `docs/extern/bridge_abi.h.md`, *bridge_term_t*.

- Any And or Or term on a table or toggle type gives a walk of the tables, by id, with rows in their order.
- Without one, the set of the fewest entries among the And terms leads, and the earlier term wins a tie. An empty set gives nothing.
- With no And or Or term at all, each archetype table is walked, and the tables of the sets are not.

On each walked row, Bridge runs every term, sets included, and keeps the entities that pass them all.
Toggle bits are not tested, as for a system: `bridge_read_column` gives them.
Singletons and direct-indexed types only take `BRIDGE_OPTIONAL`. Each member of an Or group is kept in a table or a toggle.
So a call costs one test per term and per walked row.

## Carrying a value to a new layout

A save keeps values in the layout their types had when it was written, and a type can change before the save loads.
`bridge_relay` carries one such value to the layout of the type now, by the rules of a reload: `docs/extern/bridge_abi.h.md`, *When a type changes*.
A field keeps its value when the new layout has a field of that name and that type, wherever it sits.
It keeps it too under a name whose descriptor states the old one: `docs/extern/bridge_schema.h.md`, *Renamed fields*.
A field that the new layout drops is a loss, named by its path. A new field gets zeros.

A save keeps the description of each type it wrote, as `bridge_describe` gave it, and hands it back here.

## bridge_relay_t

`bridge_relay_t` holds what `bridge_relay` reads and where it writes.

| Field | Content |
| --- | --- |
| `was` | The old descriptions, as `bridge_describe` wrote them: `was_count` buffers. |
| `was_count` | How many descriptions `was` holds: 1 or more. |
| `len` | How many bytes the old value has: the old size of its type. |
| `bytes` | The old value. |
| `out` | The room for the new value: at least the size of the type now. |
| `lost` | The room for the text of the losses, or none. |

`was[0]` describes the type of the value. Each other item describes a type that a field holds, in any order: a struct, an enum or a bitmask.
A type with no old description here is read in its layout of now. So a save passes each such type whose layout it cannot vouch for.
A field of an enum or a bitmask with no old description is refused: the integer or the constants of its type could have changed.

A host can read the descriptions from a file that it cannot trust, so `bridge_relay` trusts none of their bytes.
Descriptions that hold one another more than 64 deep are refused.
The work of a relay grows as the bytes of the descriptions and of the value do, and not as their square.
Bridge does not read the old names that an old description states.

## bridge_relay

`bridge_relay` writes the value of `bytes` into `out`, in the layout that the type has now, with `w` the world and `r` what it reads.
The type is the one of the world with the name of `was[0]`. An enum or a bitmask keeps its bytes when its integer is the same and each of its constants kept its value.
The same rule holds for each enum or bitmask field with an old description, and for the items of each such list. Another integer, or a constant gone or with another value, refuses the relay.
A constant added refuses nothing, since each old value keeps its meaning.

A list field keeps the items that its head counts, in a room that can be larger or smaller now. More items than the room of now refuses the relay.

The result is how many bytes the text of the losses has, and 0 when nothing is lost.
The text names each lost field by its path in quotes, with a comma between two.
Bridge keeps at most 239 bytes of it and cuts the rest, even within a name.
Bridge writes it, ended by a zero, only when `lost` has room for it with that zero.

The result is -1 for a null `r`, or for a call that cannot read: *Reading the world*.
It is -1 too, with a record, for a value that cannot carry: *A relay refused*.
A value holds no bit of a toggle, so `bridge_relay` tells nothing of a row that is off. A host keeps that bit beside the value: *bridge_edit_kind*.
`bridge_relay` changes nothing in the world, so a host can call it for each value before the first write.

## Writing the world

A tool of the host writes the world between two phases: a save that loads, an editor, or the net that applies a frame.
It writes as a loaded module, named by its identity, so the grants and the budgets of that module hold.
A write applies before the call returns, through the one code of a barrier: the fold, the observers, the counts and the spans.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A write in place with no barrier | The observers, the spans and the counts would each need a second path. | A profile shows the barrier of a write as a cost that matters. |
| A write that waits for the next phase | A save could not check what it wrote before the game runs. | A write must wait for the next phase by design. |
| A type that the host registers with no module | A type comes from the descriptor of a module, which owns its grants and its reload: Modular. A host that needs a type loads a module that declares it. | A type must exist with no module loaded. |
| A write of one field by its path | `bridge_write` attaches a whole value, so the host reads the value, changes the field and writes it: Minimal. | Copies of large values show in a profile. |

Each function of this part claims the world as a read does, and gives the same failure from the sink or another thread.
A refusal writes a record and changes nothing: *A write refused*.

## bridge_spawn

`bridge_spawn` gives the host entity ids out of the block that a barrier set aside for a module.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `identity` | The identity of a running module. |
| `ids` | An array of `count` items, where Bridge writes the ids. |
| `count` | How many ids to take. |

The result is 0 with each id written, and 1 with none.
The reserve holds `spawns` of the config of the module, and a barrier fills it again.
When the reserve holds fewer ids than `count`, `bridge_spawn` fills it first, as a barrier would. No system runs between two phases, so none sees it.

If a full reserve would still hold too few, the call is refused, and the reserve stays as it was.
So one call takes at most `spawns` ids, and a host that needs more calls again, with no write between.
The entity has no component until a write attaches one: `docs/extern/bridge_abi.h.md`, *spawn*.

## bridge_spawn_at

`bridge_spawn_at` makes an empty entity at each id of a list, in the ranges: *bridge_range_t*.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `ids` | An array of `count` ids. |
| `count` | How many ids. |

The result is 0 with each entity made, and 1 with none.
The index of each id lies in a range, and is free: not alive, and not held in the block of a module.
The generation of each id is from 1 to 4294967294, and the entity takes it.
So a client makes the entity of a server at its id, and a save that loads keeps its ids.
An old id of the same index and generation names the new entity again. The host that chooses the generation sees to that.

A spawn needs no grant, so the call names no module.
The entity exists at once, with no component, as one that `bridge_spawn` gives. A write attaches to it.

## bridge_spawn_in

`bridge_spawn_in` makes empty entities at the lowest free indices of one range.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `range` | The place of the range in `ranges` of the config. |
| `ids` | An array of `count` items, where Bridge writes the ids. |
| `count` | How many ids to take. |

The result is 0 with each id written, and 1 with none.
Each id has the generation that its index has now. A range that holds fewer free indices than `count` gives none.

## bridge_alloc

`bridge_alloc` copies bytes into the persistent arena of a module, as its `alloc` takes room there.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `identity` | The identity of a running module. |
| `bytes` | The bytes to copy. Null only with a `len` of 0. |
| `len` | How many bytes to copy. |

The result is the offset of the copy in the shared memory, for the module to read.
The bytes after the copy, up to a multiple of 8, are zero.
It is -1 when the arena of the module has no room left, or the call is refused. Such a call changes nothing.
The host never writes the shared memory itself: Bridge copies the bytes.
A string for a component goes in its edit instead, since the field owns its bytes: *bridge_edit_t*.

## bridge_edit_kind

`enum bridge_edit_kind` tells what an edit does.

| Item | Edit |
| --- | --- |
| `BRIDGE_EDIT_ATTACH` | Attaches the type to the entity, with `value`, as `attach` does. |
| `BRIDGE_EDIT_DETACH` | Detaches the type from the entity, as `detach` does. |
| `BRIDGE_EDIT_DESTROY` | Destroys the entity, as `destroy` does. Bridge ignores `type`. |
| `BRIDGE_EDIT_TOGGLE` | Turns the row of a toggle on or off, by `value`. The entity must hold the type once the barrier of the call has run. |
| `BRIDGE_EDIT_SEND` | Sends a message of the type, with `value`, as `send` does. The id is 0. |

An attach that adds a toggle gives a row that is on, and an attach to an entity that carries it keeps the bit. So a host that restores a row that was off attaches, then toggles off.
Bridge sets the bits of the toggle edits after the barrier of the call, and counts each column again, so the count stays right.

## bridge_edit_t

`bridge_edit_t` is one change of a list that `bridge_write` applies.

| Field | Content |
| --- | --- |
| `kind` | An item of `enum bridge_edit_kind`. |
| `type` | The index of the type in the list of `bridge_describe`. The module must have declared it. |
| `id` | The entity id. A singleton and a message have the id 0. |
| `value` | For an attach or a send, the bytes of the value, as large as the type, then the items of its lists. Null gives a value of zeros. For a toggle, one byte: 0 is off, and any other is on. Null is off. Bridge reads it for no other kind. |

An attach gives each list and string in the form of a queued change: `docs/extern/bridge_abi.h.md`, *queued*.
A head whose `at` is 0 keeps its items in the row. Else `at` tells where its items begin after the value, counted from the start of the value.
The items of each list begin at a multiple of 8.

The host holds the whole value: the bytes of the type, then, for each head whose `at` is not 0, `count` items from `at`. Bridge reads that span as memcpy does, with no bound of its own. So a head that points past the buffer of the host makes Bridge read past it.

## BRIDGE_WRITE_SKIPPED

`BRIDGE_WRITE_SKIPPED` is 2: a result of `bridge_write` that applied its list in part. Some of its edits changed nothing, and a record counts them.

## bridge_write

`bridge_write` applies a list of edits as a module, in one barrier, before it returns.

| Parameter | Content |
| --- | --- |
| `w` | The world. |
| `identity` | The identity of a running module. |
| `edits` | An array of `count` edits. |
| `count` | How many edits. |

The result is 0 when each edit applied, and 1 when none did.
It is 1 too, with a record, when a toggle edit names an entity with no row of the type. The other edits apply.

Else it is `BRIDGE_WRITE_SKIPPED`, 2, with a record, when the barrier skipped an edit of the list. The other edits apply.
Such an edit names an entity that is dead, or that an edit before it in the barrier destroyed.
A husk counts too, for an attach and for a destroy: `docs/extern/bridge_abi.h.md`, *A husk*.
A detach of a component that a live entity does not carry still gives 0.

The count is of the list alone: an edit that an observer queued in a later pass of the barrier does not count.

Bridge checks each edit as the module's own entry checks it: the grant, the type and the id: `docs/extern/bridge_abi.h.md`, *attach and detach*.
It checks the whole list before the first edit applies, so a refusal writes nothing.

The barrier is the one of a phase: the fold of the edits, the observers, the counts and the spans.
The observers that the edits trigger run in it, within `observer_passes` of the deployment.
So the next phase sees the edits as if a system of the module had made them.
`changes` of the config of the module caps the edits of one list. A longer list splits into calls, with a barrier for each.

A `count` of 0 queues nothing and still runs the barrier, then gives 0. The barrier applies what any module queued, and refills each reserve.

## Messages

Bridge gives each message to the sink in a record.
In a quote, a word in angle brackets is a part that changes. `<module>` is the identity of a module.
`<reason>` is one of the texts that follow the quote, or a text that a backend wrote.
Bridge cuts a reason after 255 bytes, and a text of its own after 511 bytes.
Each record of Bridge has the level `BRIDGE_ERR`, unless its group tells another level.

### The deployment

`bridge_create` writes one of these records when it refuses the deployment, and gives nullptr:

- `abi is unset`
- `the host is of host ABI <number>, and this is <number>`
- `threads is unset`
- `<key> is unset`
- `<key> is <number>, which is neither BRIDGE_TRUE nor BRIDGE_FALSE`
- `table_growth is <number>, which is less than 100`
- `table_hash_fill is <number>, which is not 1 to 99`
- `table_retry is <number>, which is not 1 to 99`
- `failure_gap is unset`
- `failure_gap is <number>, which is neither a time nor BRIDGE_NONE`
- `clock_ud is set, but clock is null`
- `the deployment configures no backend, and a module is run by one`
- `backend <index> has no name`
- `backend <index> has no library`
- `backend '<backend>' is named twice`
- `backend '<backend>': <reason>`
- `backend '<backend>' states a granule of <count>, and a granule is 0, or a power of two up to 1073741824`
- `backend '<backend>' states a reservation of <bytes> bytes, and the most is 4611686018427387904`
- `backend '<backend>' states a guard of <bytes> bytes, and the most is 4611686018427387904`
- `backend '<backend>' states BACKEND_COPY, and its library has no entry 'instance_copy'`
- `cannot open backend library '<path>'`
- `backend '<backend>' would not start: <reason>`
- `backend '<backend>' cannot adopt the shared memory: <reason>`
- `the deployment declares no phase, and there is none of Bridge's to run`
- `phase <index> has no name`
- `phase '<phase>' is named twice`
- `[order] pair <index> does not name two systems`
- `[order] has <count> pairs Bridge cannot read`
- `[order] contradicts itself: '<system>' would run before itself`
- `[ranges] states <count> ranges, and gives no list`
- `[ranges] range <index> holds <count> ids from <index>, and the ids are 1 to <index>`
- `[ranges] range <index> names the module '<module>', and a module is named namespace:name`
- `[ranges] ranges <index> and <index> both name the module '<module>'`
- `[ranges] ranges <index> and <index> share the id <index>`
- `[budget] <key> is unset`
- `[budget] <key> of <number> is more than an offset of 32 bits can reach`
- `[budget] types of <number>, rounded up to a multiple of 64, with four bytes for each, is more than a count of 32 bits holds`
- `[budget] references of <number>, with the entry 0, is more than a count of 32 bits holds`
- `[budget] tables, sparse_sets and 2 times types come to <number>, which is more than a count of 32 bits holds`
- `[budget] tables and sparse_sets come to <count> table ids, and a table_hash_fill of <number> holds at most <count>`
- `[budget] <key> is <number>, which is neither a count nor none`
- `[budget] heap is <number>, which is less than a block of 16 bytes`
- `[budget] cannot be satisfied: sparse_sets of <number>, with four bytes for each of <number> entities, is more than an offset of 32 bits can reach`
- `[budget] cannot be satisfied: direct_indexed of <number>, with a bit for each of <number> entities, is more than an offset of 32 bits can reach`
- `[budget] cannot be satisfied: the shared memory would be <bytes> bytes and an offset into it is 32 bits`
- `[budget] cannot be satisfied: the operating system would not give <bytes> bytes, in a reservation of <bytes> bytes`
- `[budget] cannot be satisfied: the operating system would not give storage <bytes> bytes of its own for the columns it keeps`

In the records of a key, `<key>` is a key of `bridge_config_t` outside `budget`, for example `profile`.
The record of a value that is no item is for `profile`, `validate` and `track_changes`: *bridge_flag*.
The reason of `backend '<backend>': <reason>` is `cannot open backend library '<path>'`, or a reason of `docs/extern/bridge_backend.h.md`, *Messages*.
The reason of `would not start` and of `cannot adopt` is the text of the backend.
`bridge_set_order` writes the three `[order]` records of this group too, when a new set does not name two systems, cannot be read, or contradicts itself.

### A call refused

A function writes one of these records when it refuses the call, and gives 1:

- `the world has stopped: <reason>`
- `refused: module '<module>' is pinned to the thread that loaded it, and this call comes from another`
- `phase '<phase>' is not one the deployment declared`
- `a module with no identity is refused`
- `a module with an identity of <count> bytes is refused: an identity has at most 127 bytes`
- `a module with the identity '<module>' is refused: an identity has the form namespace:name@version`
- `no module '<module>' is loaded, so none is unloaded`
- `module '<module>' is not reloaded: nothing of that name is loaded`
- `module '<module>' is not reloaded: the group names it twice`

The reason of `the world has stopped` is in *A stopped world*.
A call from another thread while a call of the world runs gives 1 and writes no record: *The library*.

### An image refused

`bridge_apply_image` and `bridge_seed_image` write this reason after `the image is refused:` or `the seed is refused:`.
The world of the host can differ from the world of the image:

- `its budget, its knobs or its phases differ from this world`
- `the cells of a type are outside [budget] columns`
- `it holds another count of sections`
- `its modules differ from the modules of this world`
- `its types differ from the types of this world`
- `it holds another count of types`
- `it names a system that this world does not have`
- `a module found a type that it cannot find here`
- `a module found types that its spans have no room for here`
- `it holds another count of systems`
- `it leaves out a system of this world`
- `the systems of a module do not follow each other in their order`
- `its references are more than [budget] references`
- `a table block is outside [budget] columns`
- `a system matches more tables than [budget] tables`
- `its messages are more than [budget] messages`
- `its tables are more than [budget] tables`
- `it holds another count of id ranges`
- `its entity index is empty or longer than [budget] entities`
- `its entity index ends before the last id range`
- `a type of the image is past [budget] types`
- `it holds more types than [budget] types`
- `a husk carries no component that a destroy keeps, or another one`

The bytes of a delta can be damaged:

- `it ends inside the section`
- `a pad byte is not 0`
- `a section holds bytes past its content`
- `bytes follow its last section`
- `a part of the cells of the delta is not 1`
- `a singleton of the delta is cut short`
- `the head of the cells of the delta is not 0 or 1, then 0`
- `an entry of the heap of the delta holds no bytes, and the image holds no block of its place and length`
- `an entry of the heap of the delta is out of its order, or its length or its flag is wrong`
- `the head of the heap of the delta is not its count, then 0`
- `the heap of the delta and its image join to another count of blocks than the delta states`
- `the delta leaves out a page that its image does not hold`
- `a page of the delta is out of its order or past its index`
- `the delta holds more pages than its entity index`
- `the index of the delta is neither whole nor in pages`
- `a module of the delta keeps ids that its image does not hold`
- `a part of the delta differs from the table of its image`
- `a column of the delta is not a column of its table`
- `a run of references of the delta is out of its order or past its pool`
- `the delta leaves out a reference that its image does not hold`
- `a page of the references of the delta is out of its order or past its index`
- `the references of the delta are neither whole nor in parts`
- `a table of the delta is out of its order`
- `a table of the delta is neither whole nor a part`
- `the tables of the delta hold more rows than its index`
- `the tables of the delta are more than [budget] columns`
- `a run of the delta is out of its order or past the rows of its table`
- `a run of a share of the delta is empty, out of its order, or past its use`
- `a share of the delta differs from its image`
- `a range of a share of the delta is not in its image, or its runs are not followed by 0`
- `the head of the heap of the delta is not 0 or 1, then 0`
- `the head of the shares of the delta is not 0 or 1, then 0`

The bytes of an image or of a joined delta can be damaged:

- `an entity of the index is not where its table holds it`
- `an id range passes over a free id of its own`
- `the free entities do not form one list, or a row of a table has no entity`
- `a list of a value names no block of its own in the heap`
- `a block of the heap belongs to no list`
- `a spawn block or a clone holds an id that its module does not hold`
- `an id is held, and no module holds it`
- `the references do not form their lists`
- `its count of references differs from the fields of its entities`
- `a row of a sparse set holds no live entity, or two rows hold one entity`
- `a direct-indexed cell is given to no live entity`
- `a husk carries no component that a destroy keeps, or another one`
- `a row holds an id outside the entity index`
- `its tables are more than [budget] tables`
- `the free or kept tables do not form one list`
- `two tables hold one set, or a system does not list the tables it matches`
- `two places of the shared memory overlap`
- `a part of the shared memory is no gap, and nothing holds it`
- `a bit is set past its count`
- `a section is out of its order`
- `a section reaches past the end of the image`
- `a queue is longer than its room`
- `a queued change breaks a rule of its op`
- `a queued change holds a value outside its rules`
- `a spawn block holds an id outside the entities`
- `it is shorter than its header`
- `it is not an image of Bridge`
- `it has another version`
- `it does not tell which types its modules found: another version of Bridge took it`
- `it is another kind of image`
- `its length differs from the length it states`
- `a flag is neither 0 nor 1`
- `a module breaks a rule of the modules`
- `a mark of a queue is out of its order`
- `a mark of a queue is not at the start of a change`
- `a reference points outside its pool`
- `a list of references starts outside its pool`
- `a column is not a type of its table`
- `a table of the rows differs from its table`
- `the rows leave out a table with rows`
- `a table holds a type that no table can hold`
- `a share is outside the persistent arena`
- `the use of a share is outside the share`
- `a share has more ranges than the image holds`
- `a gap of free space breaks the order of the gaps`
- `its free space has more gaps than the region holds`
- `a block of the heap is outside the heap or out of order`
- `its heap has more blocks than the heap holds`
- `its count of doomed blocks differs from its blocks`
- `its shares of the arena count other ranges`
- `a system breaks a rule of the systems`
- `a system matches a table outside the tables`
- `a message breaks a rule of the messages`
- `a table breaks a rule of the tables`
- `an id range takes from outside its range`
- `its header holds other ticks than its world`

Such a reason can also come from an image with no damage, if a reload changed the modules of this world. Examples are:

- A module breaks a rule of the modules, if it now states fewer `spawns` or its systems have other terms.
- A system does not list the tables it matches, if it now has other terms.
- A system breaks a rule of the systems, if it now has no terms.
- A queue is longer than its room, if its module now states a smaller `changes`.
- A queued change breaks a rule of its op, if its module can no longer write the type.

The host can be out of memory:

- `there is no memory for the check of the world`
- `there is no memory for a copy of the world`
- `there is no memory for the marks of a queue`
- `there is no memory for the ranges of a share`
- `there is no memory for the gaps of its free space`
- `there is no memory for the seed`

### A relay refused

`bridge_relay` writes this record when the value cannot carry to the layout of now:

- `no value relays: <reason>`

The reason is a refusal of a reload that the change of layout meets: `docs/extern/bridge_abi.h.md`, *At a reload*. Or it is one of these:

- `it gives no description`
- `it gives no value`
- `it gives no room`
- `description <index> is shorter than a description`
- `description <index> has <bytes> bytes, and this Bridge reads <bytes> at most`
- `description <index> is not one that bridge_describe wrote`
- `no type '<component>' is in the world`
- `type '<component>' holds itself`
- `the descriptions hold one another more than 64 deep`
- `type '<component>' is <bytes> bytes aligned to <align>, and its descriptor makes it <bytes> aligned to <align>`
- `the value has <bytes> bytes, and '<component>' had <bytes>`
- `a room of <bytes> bytes holds no value of '<component>': it has <bytes>`
- `field '<path>' of type '<type>' is an integer of <bytes> bytes here and was one of <bytes>: every value kept of it would be read as another`
- `field '<path>' of type '<type>' is of the integer <integer> here and was of <integer>: every value kept of it would be read as another`
- `field '<path>' of type '<type>' has no constant '<name>' here, which it had: a value kept of it would mean nothing`
- `field '<path>' of type '<type>': its constant '<name>' is <number> here and was <number>, and every value kept of it would mean something else`
- `field '<path>' of type '<type>' has no old description here, and a relay reads no value of it without its old width and constants`
- `field '<path>' states <count> items at <offset>, and a relay reads only the room of <count> items in the value`
- `field '<path>' holds <count> items, and its room is <count> here: a relay drops no item`

A relay short of memory gives one of these, or another reason of *Out of memory*:

- `out of memory: there was none for the descriptions`
- `out of memory: there was none for the name of description <index>`

### A match refused

`bridge_match` writes one of these records when it refuses a query:

- `no query matches: it gives no term`
- `no query matches: it gives <count> terms, and [budget] terms is <count>`
- `no query matches: term <index> names type <index>, and the world has <count>`
- `no query matches: term <index>: its operator is <number>, and a match takes BRIDGE_AND, BRIDGE_NOT, BRIDGE_OPTIONAL and BRIDGE_OR`
- `no query matches: term <index>: '<component>' is kept in no table and no sparse set, so it is stated optional`
- `no query matches: term <index>: '<component>' is kept in no table, and a group of BRIDGE_OR selects tables`
- `no query matches: term <index> is a group of BRIDGE_OR alone, which BRIDGE_AND states`

`it gives no term` names a null query, null terms, and a count of 0.

### A write refused

`bridge_spawn`, `bridge_spawn_at`, `bridge_spawn_in`, `bridge_alloc` and `bridge_write` write one of these records when they refuse the call:

- `no running module '<module>' writes`
- `module '<module>' spawns nothing: it gives no list`
- `module '<module>' spawns nothing: it holds <count> ids, and <count> are asked`
- `the host spawns nothing: it gives no list`
- `the host spawns nothing: id <index> of the list, at the index <index>, <reason>`
- `the host spawns nothing: there is no range <index>`
- `the host spawns nothing: range <index> has <count> free ids, and <count> are asked`
- `module '<module>' allocates nothing: it gives no bytes`
- `module '<module>' allocates nothing: <reason>`
- `module '<module>' writes nothing: <reason>`
- `module '<module>' toggles nothing of entity <id>: it holds no '<component>'`
- the record of the edits that change nothing, at the level `BRIDGE_WARN`: `docs/extern/bridge_abi.h.md`, *A barrier*

The reason of `the host spawns nothing` for an id is `is in no range`, `has the generation 0 or 4294967295`, or `is not free`.
The reason of `allocates nothing` is the refusal of `alloc`: `docs/extern/bridge_abi.h.md`, *Messages*.
The reason of `writes nothing` is the refusal of the entry of the edit, or one of these:

- `it gives no list`
- `it names type <index>, which it did not declare`
- `an edit of kind <kind> is no kind`
- `the value of '<component>' does not fit in its scratch arena`
- `toggle: '<component>' is kept as no toggle`
- `it may not toggle '<component>': no grant says so`
- `toggle: the id 0 is no entity`
- `send: a message is on no entity, and its id is 0`

### A module refused

`bridge_load` and `bridge_reload` write this record when the config of a module does not fit, before the module exists:

- `module '<module>' is refused: <reason>`

The reason is one of these:

- `no backend named '<backend>'`
- `it wants ABI <number> and this is ABI <number>`
- `<key> is unset`
- `<key> is <number>, which is neither BRIDGE_TRUE nor BRIDGE_FALSE`
- `<key> is <number>, which is neither a limit nor BRIDGE_NO_LIMIT`
- `<key> is <number>, which is neither an amount nor BRIDGE_NONE`
- `on_error is unset`
- `config is unset`
- `it states <count> losses, and losses is unset`
- `it states <count> losses, which is more than a count of 32 bits holds`
- `phase name <index> of its config is unset`
- `its config maps phase '<name>' twice`
- `its config maps phase '<name>' to '<phase>', which the deployment did not declare`
- `its config maps phases '<name>' and '<name>' to one phase '<phase>'`
- `its log_level of <number> is not one it can be, which is 1 to <number>`
- `its changes of <bytes> bytes is more than an offset of 32 bits can reach`
- `its spawns of <count> is more than [budget] entities of <count>`
- `its scratch of <bytes>, log_ring of <bytes> and spans of <bytes> bytes come to more than an offset of 32 bits can reach`
- `a log_ring of <bytes> bytes holds no record, and one is <bytes>`
- `it states <key>, which backend '<backend>' cannot keep`
- `hot_reload is stated, and its author states it is not reloadable`
- `'<module>' is loaded already`
- `[budget] modules of <count> is reached`
- `its persistent of <bytes> bytes does not fit in the <bytes> left of [budget] persistent`
- `it states <count> settings, and settings is unset`
- `its setting <index> has no key`
- `its setting '<key>' has the kind <number>, which is no kind of a setting`
- `its setting '<key>' is text, and its text is null`
- `its setting '<key>' is handed more than once`
- `its setting '<key>' is a list, and its list is null`
- `its setting '<key>' is a list of the kind <number>, which is no kind of an item`
- `its setting '<key>' is a list of <count> items, and its items are null`
- `its setting '<key>' is a list of text, and its item <index> is null`
- `its settings take <bytes> bytes, and its scratch arena has <bytes>`

The size of the settings counts each `bridge_given_t`, each item, and each text, rounded up to a multiple of 8: `docs/extern/bridge_abi.h.md`, *The settings*.

### A load that failed

`bridge_load` writes this record when the module fails after it exists:

- `module '<module>' did not load: <reason>`

The reason is a text of the backend, a refusal of an entry of the module, or one of these:

- `the operating system would not give its private memory of <bytes> bytes`
- `out of memory: there was none to call its <export> with`
- `out of memory: there was none for the list of its imports`
- `out of memory: there was none for the slices of its systems`
- `out of memory: there was none for its worker <slice>`
- `its copy into worker <slice> failed: <reason>`
- `its <export> answered <status>`
- `its <export> <reason>`
- `its spawns of <count> do not fit under [budget] entities of <count>`
- `its spawns of <count> do not fit in the free ids of [ranges] range <index>`
- `its spawns of <count> for each of its <count> slices do not fit under [budget] entities of <count>`
- `its spawns of <count> for each of its <count> slices do not fit in the free ids of [ranges] range <index>`
- `the entity index is outside the block`
- `it accepts the loss of '<name>', and loses nothing of that name`
- `'<system>' and '<system>' both touch '<component>' in phase '<phase>', one of them writing it, and no pair orders them`
- `'<system>' and '<system>' both attach or detach '<component>' in phase '<phase>', and no pair orders them`
- `'<observer>' and '<observer>' both touch '<component>' at the barrier, one of them writing it, and no pair orders them`
- `'<observer>' and '<observer>' both attach or detach '<component>' at the barrier, and no pair orders them`
- `'<system>' and '<system>' both touch '<component>' in phase '<phase>', one of them writing it, and their module states no order of them`
- `'<system>' and '<system>' both attach or detach '<component>' in phase '<phase>', and their module states no order of them`
- `'<observer>' and '<observer>' both touch '<component>' at the barrier, one of them writing it, and their module states no order of them`
- `'<observer>' and '<observer>' both attach or detach '<component>' at the barrier, and their module states no order of them`
- `'<system>' and '<system>' run in phase '<phase>', one of them alone, and no pair orders them`
- `'<system>' and '<system>' run in phase '<phase>', one of them alone, and their module states no order of them`
- `'<system>' would run before itself in phase '<phase>': the [order] pairs and the orders that the modules state make a cycle`
- `'<observer>' would run before itself at the barrier: the [order] pairs and the orders that the modules state make a cycle`
- `the [order] pair of '<system>' and '<system>' orders nothing: they run in different phases`

`its <export> <reason>` tells that the export did not return: the reason is the text of the backend.
`its copy into worker <slice> failed` tells that `instance_copy` failed for that slice: the reason is the text of the backend.
In the reason of the spans, `<count> tables` is the count of table ids: *The private memory*.
A conflict names the full names of the two systems. A conflict of observers is at the barrier.

A conflict of two systems of one module ends with `their module states no order of them`.
A conflict of two systems of two modules ends with `no pair orders them`.
A reason has at most 255 bytes, so long names can cut its end: `docs/extern/bridge_backend.h.md`, *backend_err_t*.

`docs/extern/bridge_abi.h.md`, *Messages* gives the refusals of the entries.

### The settings

These reasons of `did not load` tell that Bridge cannot write the settings of the module:

- `its config is '<component>', which is already the settings of module '<module>'`
- `its config is '<component>', which is not a struct its init declared`
- `its config is '<component>', which is not declared a singleton`
- `out of memory: there was none for the row of its settings`
- `its settings have a key '<key>', and '<component>' has no field of that name`
- `its setting '<key>' is <kind>, and the field it names is <kind>`
- `its setting '<key>' is <number>, which the field it names cannot hold`
- `its setting '<key>' is <number>, which the enum of the field it names cannot hold`
- `its setting '<key>' is <number>, which the bitmask of the field it names cannot hold`
- `its setting '<key>' is <number>, which is no constant of the enum of the field it names`
- `its setting '<key>' is <number>, which has a bit that no constant of the bitmask of the field it names has`
- `its setting '<key>' is '<text>', which the enum of the field it names has no constant for`
- `its setting '<key>' is <bytes> bytes of text, and the field it names holds <bytes> with the zero that ends it`
- `its setting '<key>' is a list of <count> items, and the field it names is an array of <count>`
- `its settings give a value to '<component>', and [budget] references of <count> has no room for the references that it holds`
- `its settings hold <bytes> bytes of text, and [budget] heap of <bytes> bytes has no room for them`

The kind of a setting in a reason is `a bool`, `an integer`, `a float`, `text` or `a list`.
A list fills no field that is not an array, and no array of `char`. For an item of a list, the reason names the key of the list.

### A reload

`bridge_reload` writes this record when it refuses the reload, and the module runs on as it was:

- `module '<module>' is not reloaded: <reason>`

The reason is one of these:

- `its hot_reload is false`
- `the observers of its barrier queued changes again, past the <count> passes of observer_passes, and these wait for the next barrier`
- `it runs on backend '<backend>' and a reload does not move it to '<backend>'`
- `its persistent is <bytes> and a reload states less, which a loaded module's share cannot become`
- `its persistent of <bytes> bytes does not fit in the <bytes> left of [budget] persistent`

`bridge_reload` writes these records when the new instance fails:

- `module '<module>' was not reloaded: <reason>`
- `module '<module>' is stopped: its reload failed after its old instance had been shut down. What it declared is kept`

The reason is a reason of `did not load`, or one of these:

- `type '<type>' has a field of '<field type>', which has another component layout here, and no module of the reload declares '<type>' again`
- `what it keeps another way, <count> of its components, could not be moved: [budget] tables of <count>, [budget] columns of <bytes> bytes or [budget] references of <count> has no room for the rows where they are to go, while they are still where they were`
- `out of memory: there was none to carry across the values of what it keeps another way, <count> of its components`
- `after the changes of its shutdown, <reason>`

`bridge_reload` writes this record, at the level `BRIDGE_WARN`, for each loss that the reload made:

- `module '<module>' is reloaded, and '<name>' is lost from <count> rows, as it accepted`

### An unload

`bridge_load`, `bridge_unload`, `bridge_reload` and `bridge_destroy` write this record when `shutdown` fails:

- `module '<module>': <reason>; its teardown continues`

`bridge_unload` writes these records, at the level `BRIDGE_WARN`:

- `'<component>' is stripped, and <count> rows stay in a second table of their archetype: [budget] columns of <bytes> bytes has no room to join them to the first`
- `'<component>' is deleted, and <count> entities lose only it: [budget] tables of <count> or [budget] columns of <bytes> bytes has no room for their husks`

`bridge_reload` writes the last two when a component that a new instance does not declare goes.
Rows in a second table make a second span of the same archetype.

### A phase

`bridge_run_phase` and each other function that runs a barrier write these records:

When records were held back, the record of a failure ends with a count of them: *Failures*.

- `system '<system>' failed: <reason>`
- `observer '<observer>' failed: <reason>`
- `it answered <status>`
- `module '<module>' is stopped: its system '<system>' reached its max_system_failures of <count>`
- `module '<module>' is stopped: it reached its max_system_failures of <count>, by entities it changed that could not be placed`
- `module '<module>' is stopped: it reached its max_system_failures of <count>, by destroys of entities that carry nothing it may write`
- `module '<module>' is stopped: it reached its max_system_failures of <count>, by attaches or detaches of an id that spawn never handed it`
- `module '<module>' is stopped: what its queries match no longer fits in its spans of <bytes> bytes`
- `module '<module>': its spans of <bytes> bytes have no room for all that its shutdown can read, so what has no room is empty`
- `module '<module>' is stopped: the list of its system or observer '<name>' no longer fits in its spans of <bytes> bytes`
- `module '<module>': [budget] tables of <count> is used up. Not applied, of the changes it asked: <count>`
- `module '<module>': [budget] columns of <bytes> bytes is used up. Not applied, of the changes it asked: <count>`
- `module '<module>': [budget] references of <count> is used up. Not applied, of the changes it asked: <count>`
- `module '<module>': [budget] heap of <bytes> bytes is used up. Not applied, of the changes it asked: <count>`
- `module '<module>': [budget] messages of <bytes> bytes is used up. Not applied, of the changes it asked: <count>`

The reason of `failed` is `it answered <status>`, the text of the backend, or a refusal of an entry.
For an observer, a record that names a system names the observer.
The records of this group name a system or an observer by the name that its module gave, and not by its full name: *bridge_order_t*.

These records, at the level `BRIDGE_INFO`, tell that a system gave `BRIDGE_END` or `BRIDGE_AGAIN`:

- `system '<system>' asks for the end of the run`
- `system '<system>' asks for its phase again`

This record, at the level `BRIDGE_WARN`, counts the lines that a full log ring dropped:

- `<count> log lines were dropped: its ring holds <count>`

This record, at the level `BRIDGE_WARN`, tells that the clock of the host went back: *The clock*.
When the world is destroyed, a count still held ends `the clock of the host went back` as *Failures* tells.

- `the clock of the host went back on <count> reads, so Bridge kept its last time`
- `the clock of the host went back`

This record, at the level `BRIDGE_WARN`, counts a module's broken log lines of a barrier. It gives the count with a level above 7 and the first such level, and the count whose text lay outside the scratch arena:

- `<count> log lines had a level above 7, the first was <level>, and <count> had text outside the scratch arena`

### A stopped world

Bridge writes one of these records when a module of `BRIDGE_FAIL` stops the world:

- `the world has stopped: module '<module>' failed and its on_error is fail`
- `the world has stopped: module '<module>' was stopped and its on_error is fail`
- `the world has stopped: module '<module>' could not be reloaded and its on_error is fail`

Each later call that the stopped world refuses writes the same record.
Bridge writes one of these records, at the level `BRIDGE_NOTICE`, when the world runs again:

- `the world runs again: module '<module>' is back`
- `the world runs again: module '<module>' is unloaded, and it goes on without it`

### Out of memory

A function that cannot get memory writes this record, and fails as for any other refusal:

- `out of memory: there was none for <what>`

`<what>` names what Bridge needed the memory for.
Bridge takes memory only in the functions that make or destroy a world, load, reload or unload a module, write, or set the order.
It never takes memory in a phase or at a barrier. A function that fails for want of memory leaves the world as it was.
