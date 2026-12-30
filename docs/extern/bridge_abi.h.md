# include/bridge_abi.h

`include/bridge_abi.h` is the module seam: Bridge and each module compile it.
It gives the twelve entries that a module calls, and the layouts that a module reads with plain loads.

## The layouts

The header tells how to find data, and never what data there is: it holds no component and no field of a component.
A module reads the structs of the header with plain loads.
Thus each field has a fixed width, and the header asserts the size and the offset of each field.
A module and Bridge that disagree about a layout do not both compile.

The compiler adds no padding: a gap is a field `pad`. Write zero into it. Nobody reads it.

An enum has the width of its place: 1 byte in `bridge_term_t`, and 4 bytes in each other struct.
A module in another language cannot include this header. It needs the same layouts, written in its language.
A module that compiles with `include/bridge_abi.h` is a work based on Bridge: `readme.md`, *License*.

## BRIDGE_ABI

`BRIDGE_ABI` is the number of the module seam: the version of the layouts and the entries of this header.
The number is 1.
A module states the number that it was built against.
The host gives it in `abi` of `bridge_module_config_t`: `docs/extern/bridge.h.md`, *bridge_module_config_t*.

A load refuses a module of another number. `abi` of `bridge_header_t` holds the number of Bridge.
The number follows the rule of `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.

## The exports

A module is code that Bridge runs through a backend. How to write a module for a backend is the business of that backend.
A module exports these functions. Each one takes nothing and gives an `int32_t` status. 0 is a success.
Each other value is a failure, except `BRIDGE_END` from a system or an observer, and `BRIDGE_AGAIN` from a system: *BRIDGE_END* and *BRIDGE_AGAIN*.

| Export | When Bridge calls it |
| --- | --- |
| `init` | One time, in `bridge_load`. It declares the types, registers the systems and the observers, and can make entities. |
| `reload` | In `bridge_reload`, in the new instance. It declares and registers as `init` did, and the storage stays. |
| `shutdown` | In `bridge_unload` and in `bridge_destroy`, and in `bridge_reload` for the old instance. Also in `bridge_load` and `bridge_reload` for a new instance whose `init` or `reload` gave 0, when the load or the reload fails. |
| A system | One time in each run of its phase. |
| An observer | At a barrier, if an entity triggered it. |

Each module exports `init`, `shutdown` and `reload`. A load fails if one of them is missing.
A status of a failure and a call that did not return are the same failure.

No export runs for each frame. A thing to do in each frame is a system.
A module does not call another module. It writes data, and the module that subscribes to that data acts.

### The state of a module

A module keeps its state in the world: in components, singletons and its share of the persistent arena.
A global variable of a native module can outlive a load. A loader can keep a library after its close, so the next load finds the old values.
Thus `init` sets each global variable of the module, and `reload` keeps it.
A run of a split system writes no global, since its slices share the globals of a native module.
State in a global breaks a rollback, since an image holds only the world.

## BRIDGE_END

`BRIDGE_END` is the status of a system or an observer that asks for the end of the run. Its value is `INT32_MAX`.
The value is far from the usual codes of a failure, thus a module that fails does not end a run by chance.

A status of `BRIDGE_END` is no failure. Bridge writes no record of a failure, and the failure budget counts a run that succeeded.
Bridge writes a record at the level `BRIDGE_INFO` that names the system: `docs/extern/bridge.h.md`, *A phase*.
`bridge_run_phase` then tells the host: `docs/extern/bridge.h.md`, *bridge_run_phase*.
The host decides what the end of the run is.

`init`, `reload` and `shutdown` do not ask for the end. From them, `BRIDGE_END` is a failure, as each other status that is not 0.

## BRIDGE_AGAIN

`BRIDGE_AGAIN` is the status of a system that asks for its phase again. Its value is `INT32_MAX - 1`.
Thus a host can run a fixed phase some times in one round, and the steps of the modules of that phase take turns.

A status of `BRIDGE_AGAIN` is no failure, as a status of `BRIDGE_END` is.
Bridge writes a record at the level `BRIDGE_INFO` that names the system: `docs/extern/bridge.h.md`, *A phase*.
`bridge_run_phase` then tells the host, and the host decides if it runs the phase again: `docs/extern/bridge.h.md`, *bridge_run_phase*.

Only a system asks for its phase again. From an observer, and from `init`, `reload` and `shutdown`, `BRIDGE_AGAIN` is a failure, as each other status that is not 0.

## The memories

A module imports each thing from the namespace `BRIDGE_NAMESPACE`, `bridge`. It imports two memories by name:

| Constant | Name | Memory |
| --- | --- | --- |
| `BRIDGE_SHARED` | `shared` | The shared memory of the world: the entity index, the table directory, the components and the persistent arena. Each module reads it. |
| `BRIDGE_PRIVATE` | `private` | The private memory of the module: its header, its scratch arena, its log ring and its span region. |

A module gets only the memories that it imports. Only the module and Bridge read its private memory.
An offset into a memory counts from the start of that memory.

Offset 0 of the shared memory is reserved. Thus an offset of 0 says absent.
Bridge keeps its first 8 bytes 0 for the life of the world, and writes none of them.
The empty column of a kept table reads them. Its bits are at offset 0, and its count of rows that are on is at offset 4.

The private memory holds, in this order: the header at offset 0, the scratch arena, the log ring and the span region.
The config of the module sizes them: `docs/extern/bridge.h.md`, *The private memory*.
A module that reaches any cell imports its private memory, since the header there bounds each access. Both backends refuse an instance without it.

## bridge_header_t

`bridge_header_t` is at offset 0 of the private memory, and tells where each region of the module begins.
Bridge writes it. The module writes only `scratch_used` and `ring_head`.

| Field | Content |
| --- | --- |
| `abi` | The `BRIDGE_ABI` of Bridge. |
| `scratch` | Where the scratch arena begins. A backend reads it here, and never assumes it. |
| `scratch_len` | The size of the scratch arena, in bytes. |
| `scratch_used` | How many bytes of the scratch arena are in use. The module adds to it, and each barrier sets it to 0. |
| `ring` | Where the log ring begins. |
| `ring_len` | How many records the log ring holds: a power of 2. |
| `ring_head` | How many lines the module wrote since the instance started, the dropped lines included. After 4294967295 it is 0. |
| `ring_tail` | How many records Bridge read since the instance started. After 4294967295 it is 0. |
| `queries` | Where the query slots begin: a `bridge_query_t` for each slot that `add_system` gave. |
| `column_base` | Where `column_base` begins: a `uint32_t` for each table and each type that the module declared. |
| `types` | How many types the module declared. |
| `tables` | How many table ids there are, 0 included. |
| `entity_index` | Where the entity index begins, in the shared memory. |
| `entities` | How many items of `bridge_entity_t` the entity index has. |
| `barriers` | How many barriers the world made before it dispatched the system that runs. |
| `place` | The place of the system that runs in its phase, from 0. |
| `system` | The slot of the system that runs, among the systems or the observers of the module. |
| `observer` | 1 if an observer runs, and 0 if a system runs. |
| `log_level` | The `log_level` of the config of the module: `docs/extern/bridge.h.md`, *bridge_module_config_t*. |
| `observers` | Where the observer slots begin: a `bridge_list_t` for each slot that `observe` gave. |
| `kept` | Where the kept cells begin: a `uint32_t` for each type that the module declared. |
| `rows` | Where a `uint32_t` for each table begins, in the shared memory: how many rows the table has. |
| `blocks` | Where a `uint32_t` for each table begins, in the shared memory: where the ids of the rows of the table are. |
| `stride` | Where a `uint32_t` for each declared type begins: the size of the type, in bytes. |
| `write` | Where a `uint32_t` for each declared type begins: 1 if the module can write the type, and 0 if not. 0 for a type that holds references: *References*. |
| `kind` | Where a `uint32_t` for each declared type begins: the storage layout of the type, an item of `enum bridge_storage`. |
| `owned` | Where the owned ranges of the module begin: a count, and then that many ranges of the shared arena. |
| `arena_lo` | The low bound of the shared arena that the module can read, in the shared memory. |
| `arena_hi` | The high bound of the shared arena that the module can read, in the shared memory. |
| `changes_left` | What is left of the room of `changes` until the next barrier, in bytes: `docs/extern/bridge.h.md`, *The reservations*. |
| `settings` | Where the list of the settings of the module begins: *The settings*. 0 when the list is empty, and after the first barrier. |
| `setting_count` | How many settings the list holds. 0 after the first barrier. |
| `access` | Where the row of access of the system that runs begins: *Access*. 0 while no system runs. |
| `size` | The size of the header in bytes, 148 or 152: *The size of the header*. |
| `heap_lo` | The low bound of the heap, in the shared memory: *Lists*. |
| `heap_hi` | The high bound of the heap, in the shared memory. |
| `lists` | Where a `uint32_t` for each declared type begins: *The cells of a list*. It holds where the record of its lists is, in the shared memory, or 0 for none. |

Bridge writes `barriers`, `place`, `system`, `observer` and `access` before each dispatch.
`system` is `0xFFFFFFFF`, and `observer` and `access` are 0, while no system runs, for example in `init`.

Bridge writes `changes_left` when the instance starts and after each change that the module queues.
It also writes it at the barrier that applies the changes, and when an image gives the module a queue.
A module can read it before an `attach`, a `detach` or a `destroy`.
Thus the module can wait for the next barrier to make a change that does not fit, and its invocation does not fail.

`BRIDGE_CHANGE_HEAD` is the bytes that each change takes of `changes_left`: 24.
`BRIDGE_CHANGE_BYTES(n)` is the bytes of a change with a value of `n` bytes: `BRIDGE_CHANGE_HEAD`, and `n` rounded up to a multiple of 8.
A `detach` and a `destroy` take `BRIDGE_CHANGE_BYTES(0)`. An `attach` takes `BRIDGE_CHANGE_BYTES` of the size of its value.
A `clone` of `count` sources takes `BRIDGE_CHANGE_BYTES(16 * count)`, and a `resize` takes `BRIDGE_CHANGE_BYTES(8)`.
A `send` takes `BRIDGE_CHANGE_BYTES` of the size of its type.

An `attach` of a list whose items lie in the scratch arena also takes those items, rounded up to 8 bytes: *Lists*.
A change fits while its bytes are at most `changes_left`.

The capability table is `column_base`, `kept`, `stride`, `write` and `kind` in the private memory, and `rows` and `blocks` in the shared memory.
A module names a cell by a coordinate: a slot, a location, and an offset in the cell.
The location is a table and a row, or an entity id, or nothing for a singleton.
`column_base`, `kept`, `rows`, `blocks`, `stride`, `write` and `kind` turn the coordinate into an offset into the shared memory.
A backend that does not trust a module reads a cell only through them, and stops a module that reaches past what it declared.

`owned` lists the ranges of the shared arena that the module can write, up to `BRIDGE_OWNED_CAP` of them.
The count comes first, and then that many pairs of an offset and a length.
`arena_lo` and `arena_hi` bound the bytes of the shared arena that the module can read.
`heap_lo` and `heap_hi` bound the heap, where the blocks of the lists lie. A module reads a block, and never writes past it.

### The size of the header

`size` of the header tells how many bytes the header has.
For a `split` of 1, it is `sizeof(bridge_header_t)`, 148 bytes, the header of v0.16.0.
For a larger `split`, it is `BRIDGE_HEADER_SPLIT`, 152 bytes: a `bridge_slice_t` follows the header, at `BRIDGE_SLICE_AT`.
A module reads the `bridge_slice_t` only in a header of 152 bytes. In a header of 148 bytes, it runs slice 0 of 1.
Neither size moves the scratch arena, which begins at byte 152.

`bridge_header_t` keeps its 148 bytes. A backend that knows only `sizeof(bridge_header_t)` thus runs each module of `split` 1, built on either header file.

| Field of `bridge_slice_t` | Content |
| --- | --- |
| `slice` | The slice of the call that runs, from 0. |
| `slices` | How many slices the call has. |

Bridge writes it before the backend creates the instance, so the backend reads it in `instance_create`.
A backend refuses an unknown size with one line: `the header has <size> bytes, and this backend knows only a header of <known>`.
Thus a backend built for another header fails the load, and never writes over a field that it does not know.

Slice `i` of a table of `n` rows is the rows from `n * i / slices` to `n * (i + 1) / slices`, in 64 bits, rounded down.
A slice writes in place only the rows of its slice. It reads other rows only of the types that the system does not write.

A split system writes no singleton and no kept cell in place. It attaches, and the barrier applies the changes of the slices in slice order.
Mass merges the command buffer of each job after the jobs in the same way.
A split system writes no global of its module, since the slices run at once. An observer never splits.
The idle test, the change ticks and the switch of a system hold for the system, not for each slice.

On a backend that copies, such as BB-Wasm, a worker gets the own memory of the module after `init` or `reload`. It does not get later writes.
On a backend whose instances share their globals, such as BB-Native, the slices share the own memory of the module: `docs/extern/bridge_backend.h.md`, *instance_copy*.

The split adds one item of `run`, one key of the module config and the two fields of `bridge_slice_t`.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Batches of a stated row count, handed to free instances, as Bevy and Unity do | The instance of a batch depends on the timing, and so do the ids that `spawn` gives: Deterministic. A batch size, a queue and a scheme of ids add to the API: Minimal. | A profile where the slices of one system take times that differ by more than the gain, with a scheme of ids for each batch. |
| Threads of a module inside one call | Wasm has no threads here, and the calls of an instance stop being one at a time: Portable, Deterministic. | A backend whose modules run threads inside the pool, with a stated order of their changes. |
| A check of the slices with ThreadSanitizer | A module loaded with `dlopen` brings a second runtime, which ThreadSanitizer does not support. Windows has no ThreadSanitizer: Portable. | - |

A field that `BRIDGE_ABI` 1 adds grows the header and keeps `BRIDGE_ABI` at 1, while the seam is not complete.
The backends move in lockstep with Bridge: each release names the header size that its backends must know.

## The scratch arena

The scratch arena holds short-lived bytes: a value for an entry, the text of a log line, a name.
A module puts bytes above `scratch_used`, and adds their size to `scratch_used`.
Each barrier sets `scratch_used` to 0. Thus an offset into the scratch arena is good until the next barrier: the end of the phase, or an exclusive system.
Each address that an entry gets is an offset into the private memory, in the scratch arena.
A module writes the bytes there, and gives where they are.

An entry reads what it gets during the call. Thus a module can put a value above `scratch_used` for one call, and not count it.
The text of a log line stays until the barrier. Count it in `scratch_used`.

## The settings

Before `init`, and before `reload`, Bridge writes the settings of the config into the scratch arena. A module reads them there, and declares from them.
The list starts at `settings`, the start of the scratch arena, and holds `setting_count` items of `bridge_given_t`.
`scratch_used` starts at the end of the list, rounded up to a multiple of 8. Thus the bytes that the module puts in the scratch arena go above it.

The first barrier sets `settings` and `setting_count` to 0, as it sets `scratch_used` to 0. A module that needs a setting later keeps it.
A module reads the list, and does not write it.

| Field | Content |
| --- | --- |
| `key` | Where the key is, in the private memory. |
| `key_len` | How many bytes the key has. |
| `kind` | The item of `enum bridge_given_kind` that tells the field of `v`. |
| `item` | For a list, the kind of each item, as the host stated it. It can be 0 for a list of no item. It is 0 for a value that is no list. |
| `v` | The value: a `bridge_given_value_t`. |

`bridge_given_value_t` is a union of 8 bytes. `kind` tells which field holds the value:

| `kind` | Field of `v` | Value |
| --- | --- | --- |
| `BRIDGE_GIVEN_BOOL` | `b` | 1 for true, and 0 for false. |
| `BRIDGE_GIVEN_INT` | `i` | An `int64_t`. |
| `BRIDGE_GIVEN_FLOAT` | `f` | A `double`. |
| `BRIDGE_GIVEN_TEXT` | `text` | `at`, where the text is in the private memory, and `len`, its bytes. |
| `BRIDGE_GIVEN_LIST` | `list` | `at`, where the items are in the private memory, and `count`, how many there are. Each item is a `bridge_given_value_t` of the kind `item`. |

The kinds have the values of `enum bridge_setting_kind` of `include/bridge.h`. No text ends with a zero byte.
The size of `bridge_given_t` is 24 bytes, and its alignment 8.

The order is stated. The entries come first, in the order of the config. The items of each list follow, in the order of the settings.
Then come the texts: for each setting, its key, then its text or the texts of its items.

## The log

A module writes a line of its log into its log ring, with no call. Each barrier gives the lines to the sink of the host.
`enum bridge_log` names five of the eight levels of a line, with the numbers of `enum bridge_level`: `docs/extern/bridge.h.md`, *bridge_record_t*.

| Item | Value |
| --- | --- |
| `BRIDGE_LOG_ERR` | 3: an error. |
| `BRIDGE_LOG_WARN` | 4: a warning. |
| `BRIDGE_LOG_NOTICE` | 5: a normal but significant condition. |
| `BRIDGE_LOG_INFO` | 6: information. |
| `BRIDGE_LOG_DEBUG` | 7: detail. |

A line is a `bridge_log_record_t` of 32 bytes:

| Field | Content |
| --- | --- |
| `barriers` | `barriers` of the header, when the module wrote the line. |
| `place` | `place` of the header, when the module wrote the line. |
| `system` | `system` of the header, when the module wrote the line. |
| `observer` | `observer` of the header, when the module wrote the line. |
| `level` | The level of the line: 0 to 7. Lower is worse. Bridge gives a level above 7 to the sink as 7, with the text of the line. It counts the line at the barrier: `docs/extern/bridge.h.md`, *A phase*. |
| `pad` | 2 bytes of padding. |
| `text` | Where the text of the line is: an offset into the private memory, in the scratch arena. |
| `len` | How many bytes the text has. |
| `arg` | Two numbers: a value, and what it is set beside. |

To write a line, do these steps:

1. If the level is above `log_level` of the header, stop.
2. Keep `ring_head` as the head, and write the head plus 1 into `ring_head`.
3. If the head minus `ring_tail` is `ring_len` or more, the ring is full: stop.
4. Put the text in the scratch arena, and count it in `scratch_used`.
5. Write the record at the index of the head modulo `ring_len`, in the ring.

A full ring drops the line, and the next barrier tells the host how many lines it dropped.
A line whose text is not in the scratch arena gets a text of Bridge: *The log line*.

## bridge_entries_t

`bridge_entries_t` gives the names and the signatures of the fifteen entries that a module calls.
It is no layout: no memory holds it.
A backend gives the entries to a module under these names, in the namespace `BRIDGE_NAMESPACE`.
How a module reaches an entry, for example as an import or in a table, is the business of the backend.

| Entry | Parameters | Result | When |
| --- | --- | --- | --- |
| `declare` | `at` | The slot of the type. | In `init` and `reload`. |
| `add_system` | `at` | The slot of the system. | In `init` and `reload`. |
| `observe` | `at` | The slot of the observer. | In `init` and `reload`. |
| `spawn` | None. | The id of a new entity. | At any time. |
| `destroy` | `id` | None. | At any time. |
| `attach` | `id`, `slot`, `ptr` | None. | At any time. |
| `detach` | `id`, `slot` | None. | At any time. |
| `alloc` | `len` | An offset into the persistent arena. | At any time. |
| `describe` | `at` | How many bytes the description has. | At any time. |
| `find` | `at` | The slot of a type of the world, or `BRIDGE_NO_SLOT`. | At any time. In a phase, a new slot comes after the barrier: *find*. |
| `queued` | `out`, `len` | How many bytes the changes of the module take. `out` and `len` are a room of the scratch arena. | At any time. |
| `holders` | `at` | How many entities name the target in a component of the slot. | At any time. |
| `clone` | `at` | How many new ids it wrote. | At any time. |
| `resize` | `at` | None. | At any time. |
| `send` | `slot`, `ptr` | None. | At any time. |

`at` is where the struct of the entry is, in the scratch arena. An id has 64 bits, and each other value has 32 bits.
A slot is the number of a type, a system or an observer among those of the module, from 0.
The barrier after the call applies `destroy`, `attach`, `detach`, `clone`, `resize` and `send`.
In an exclusive system, each of them applies before the entry returns: *add_system*, *An apply*.

An entry that cannot do what it gets refuses the call. Then the invocation that made the call fails.
The first refusal of an invocation is its reason: *Messages*.
On a backend that can stop the module, a refused call does not return.
On another backend, the call returns, and the invocation fails when it ends.

A refused call changes nothing. In a system or an observer, what the invocation did before that call stays.
Thus the barrier applies the changes that it queued before, and the module keeps the ids and the bytes that it took.
In `init`, nothing stays: `docs/extern/bridge.h.md`, *bridge_load*.
In `reload`, only what it wrote over the bytes of the old instance stays: `docs/extern/bridge.h.md`, *bridge_reload*.

### The size of a struct

Each struct that an entry gets at `at` begins with `struct_size`: `bridge_declaration_t`, `bridge_system_statement_t`, `bridge_observer_statement_t`, `bridge_lookup_t`, `bridge_holders_t`, `bridge_clone_t` and `bridge_resize_t`.
The entry reads it first, and refuses each other value than the size that this Bridge reads.
Thus a module built against an older `bridge_abi.h` is refused, and never misread.
So no statement is a format that lasts, and a new field may go inside it, as `on_clone` did in `bridge_declaration_t`.
A description lasts, so its fields keep their place: *The size of a description*.
In each older layout, the first field is the offset of a name in the scratch arena, which is above the size of each struct.

## declare

`declare` declares a type: a component, or a struct, an enum or a bitmask that a field names.
It gets `at`: where a `bridge_declaration_t` is, in the scratch arena. It gives the slot of the type.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_declaration_t)`: *The size of a struct*. |
| `name` | Where the name of the type is, in the scratch arena. |
| `name_len` | How many bytes the name has: 1 to 127. |
| `kind` | What the descriptor describes: an item of `enum bridge_kind`. |
| `size` | The size of the type in bytes: `sizeof` of the type. |
| `align` | The alignment of the type: `alignof` of the type. |
| `desc` | Where the descriptor of the type is, in the scratch arena. |
| `desc_len` | How many bytes the descriptor has, with no zero at its end. |
| `on_unload` | What the last unload of the type does to its entities: an item of `enum bridge_on_unload`. |
| `storage` | The storage layout of the type: an item of `enum bridge_storage`. |
| `on_destroy` | What the destroy of an entity does to the component: an item of `enum bridge_on_destroy`. |
| `on_clone` | Whether `clone` copies the component: an item of `enum bridge_on_clone`. |

Zero in `kind`, `on_unload`, `storage`, `on_destroy` or `on_clone` is unset. `declare` refuses it, and each value that is not an item.
The name of a type has a namespace: `game:Position`. *Grants* tells which namespaces a module can declare.
`docs/extern/bridge_schema.h.md` tells how to write a descriptor.
Bridge lays the type out from its descriptor, and refuses a type whose `size` or `align` is different.

`declare` is idempotent. The first module that declares a type makes it.
A later module gets a slot of its own for the same type.
Each module that declares a type states the same descriptor, the same kind, the same storage layout, the same `on_destroy` and the same `on_clone`.
`declare` refuses a different one, but at a reload: *When a type changes*.
Bridge compares the descriptors byte for byte: `docs/extern/bridge_schema.h.md`, *Layouts*.

`declare` has no flag to declare a type only if a grant names it.
A type of another namespace that no grant names is an error of the deployment: `declare` refuses it with its name, and the load fails.
A module that can work without a type states that in a setting, and then does not declare the type.

## bridge_kind

`enum bridge_kind` tells what a declared type is.

| Item | Kind |
| --- | --- |
| `BRIDGE_STRUCT` | A struct. |
| `BRIDGE_ENUM` | An enum. |
| `BRIDGE_BITMASK` | A bitmask. |
| `BRIDGE_TAG` | A tag: a component with no bytes. Its `size` is 0, and it has no descriptor. |

A tag tells that an entity is one of something, and has no value. Standard C has no struct with no member, thus a tag is a kind of its own.
Each storage layout can keep a tag. A module gives, takes, matches and observes a tag as a component with bytes.

`BRIDGE_CARRIED`, 1, is what a module gets for a tag where it gets the place of a value.
It is the base in a span, the cell in `column_base`, and the cell in the index of a sparse set.
A tag that is a singleton has it in its kept cell while it is set.
1 is not zero, which says absent, and is the place of no value.
A toggled tag gets where its column would begin, and a direct-indexed tag where its cells would begin: a module finds its bits from there.

A kept table has 0 rows and no columns: `table_keep` of `docs/extern/bridge.h.md`.
Each type with bytes that it carries, and each toggled tag, has `BRIDGE_EMPTY_COLUMN`, 16, in `column_base`. A tag that is not toggled has `BRIDGE_CARRIED`, as in any table.
Thus a matched term has a base that is not 0, in each table of a span.

The empty column has no value. Its bits and its count of rows that are on sit in the reserved bytes at offset 0, so its count reads 0.
A walk that reads the count before it tests the rows thus stays in bounds, and a walk of 0 rows reads no value.

| Base not used | Why | The condition that brings it back |
| --- | --- | --- |
| 0 | A group of `BRIDGE_OR` reads 0 as a lack of the member. | None. |
| `BRIDGE_CARRIED` | The base less 12 wraps, so a module that reads the count first reads out of bounds or traps. | No released SDK reads the count or the bits before it tests the rows. |
| A shared column of no rows | It takes room of `[budget] columns` for what the reserved bytes give. | A backend must bound each base to the column space. |

## bridge_on_unload

`enum bridge_on_unload` tells what happens to the entities of a component when the last module that declares it unloads.

| Item | The component goes, and |
| --- | --- |
| `BRIDGE_STRIP` | The entity stays, also with nothing on it. |
| `BRIDGE_SWEEP` | Bridge destroys an entity with nothing left on it. |
| `BRIDGE_DELETE` | Bridge destroys each entity that carried the component, as *destroy* does. |

The policy of the module that unloads last applies. A component that another loaded module declares stays, with its rows.
A strip takes no memory and does not fail. A strip that has no room to join two tables leaves the two: `docs/extern/bridge.h.md`, *An unload*.
An id of an entity that a sweep or a delete destroyed is stale: *bridge_entity_t*.
An entity that must outlive the unload of another module carries a component of the module that holds it.

A husk whose last component goes is destroyed, whatever the policy: *destroy*, *A husk*.
The id of a husk stays good, also after a delete.
A delete leaves a husk where another loaded module keeps a component of `BRIDGE_ON_DESTROY_KEEP` on the entity.
Without room for the husk, the entity loses only the component, as with `BRIDGE_STRIP`: `docs/extern/bridge.h.md`, *An unload*.

## bridge_on_destroy

`enum bridge_on_destroy` tells what the destroy of an entity does to the component.

| Item | The component |
| --- | --- |
| `BRIDGE_ON_DESTROY_REMOVE` | Goes with the entity. |
| `BRIDGE_ON_DESTROY_KEEP` | Stays, and keeps the entity as a husk until a module detaches it: *destroy*, *A husk*. |

A singleton is never destroyed, thus it states `BRIDGE_ON_DESTROY_REMOVE`.
A module keeps in a component of `BRIDGE_ON_DESTROY_KEEP` what it must release when the entity goes, for example an object of a GPU.
Its `shutdown` releases what each of these components holds, because the unload of the last declarer of a component and `bridge_destroy` remove the component.

## bridge_on_clone

`enum bridge_on_clone` tells whether `clone` copies the component.

| Item | The component |
| --- | --- |
| `BRIDGE_ON_CLONE_COPY` | Goes to each copy, unless it is of `BRIDGE_ON_DESTROY_KEEP`. |
| `BRIDGE_ON_CLONE_SKIP` | Stays on the source alone. |

A prefab is a tag of `BRIDGE_ON_CLONE_SKIP`: each copy of the template lacks it, and the template keeps it.
A singleton is on no entity, so it may state either item.

## Storage layouts

`enum bridge_storage` is the storage layout of a component: how Bridge keeps it.
The author states it, since the code that reads the component depends on it.

| Item | The component is | Use it for |
| --- | --- | --- |
| `BRIDGE_TABLE` | A column of the table of the archetype of its entity. | What systems read together, row by row. |
| `BRIDGE_SPARSE_SET` | An array of its own, with an index by entity. It is in no archetype. | What comes and goes, and what few entities carry. |
| `BRIDGE_TOGGLE` | A column of a table, and a bit for each row that tells whether the row is on. | What an entity always has, and sometimes does not use. |
| `BRIDGE_DIRECT_INDEXED` | A cell for each entity. It is in no archetype. | What a module reaches by id much more often than it walks. |
| `BRIDGE_SINGLETON` | One value for the deployment, on no entity. | One value, for example the settings of a module. |
| `BRIDGE_MESSAGE` | A value that a barrier hands to observers, on no entity and in no table. | An event, with no entity for each: *send*. |

In this section, `e` is the low 32 bits of the id of an entity. Each offset is an offset into the shared memory.
Test an id that did not come from this view first, for each layout: *bridge_entity_t*.

- A table: `column_base` gives where the column is.
- A sparse set: the kept cell holds where its index is: a `uint32_t` for each `e`, that holds where the value is, or 0.
- A toggle: the `uint32_t` 16 bytes before the column holds where its bits are. Bit `r` tells whether row `r` is on.
- A toggle: the `uint32_t` 12 bytes before the column holds how many rows of the table are on.
- Direct-indexed: the kept cell holds where the cells are, and cell `e` is the value of the entity.
- Direct-indexed: the `uint32_t` 16 bytes before the cells holds where its bits are. Bit `e` tells whether the entity has a value.
- A singleton: the kept cell holds where its value is, or 0 while it has none.

The bits are 64-bit words: bit `n` is bit `n` modulo 64 of word `n` divided by 64.
A system turns a row of a toggle on or off: it writes the bit, with a term of `BRIDGE_WRITE`. No observer hears it.

The count is current at every point where a module can read it. Two writers keep it:

| Writer | When it writes the count |
| --- | --- |
| A backend | Each toggle write that flips a bit adds 1 or takes 1 at once. A write that leaves the bit as it was changes nothing. |
| Bridge | Each barrier counts the bits of each live table again. The end of each level counts each toggle that a system of the level writes. Its count is the authority. |

Any other writer of toggle bits keeps the count the same way, as a backend does.
A walk skips a table whose count is 0, and reads a table whose count is its row count with no test of a bit. Else it tests each bit.
A raw write of a bit, past the toggle write of the backend, makes the count wrong until Bridge counts again.
With a write term, that is the end of the level. With no write term, it is the next barrier.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| An entity that each query skips unless it names the filter, as `Disabled` of Bevy | A filter that holds by default gives a meaning to an absence: Explicit. A module does the same with a tag type and a term of `BRIDGE_NOT`. | A project must hide an entity from modules that never name its tag, such as mods built before it. |

An attach gives a toggle that is on. An attach of a toggle that the entity carries writes the value, and keeps the bit.
After a `detach` in the same barrier, the entity does not carry it, so the toggle is on.
`attach` and `detach` give and take a singleton with the id 0. A system writes a field of a singleton where it is, with a term of `BRIDGE_WRITE`.

The cells of a direct-indexed component take its size for each entity of `entities`, from `columns`, at `declare`.
A singleton takes its size from `columns`, at `declare`.
A system cannot walk a singleton or a direct-indexed component: *bridge_term_t*.

## Grants

The name of a component has a namespace, for example `mymod:Explosion`.
A module has the namespace that its identity names: `docs/extern/bridge.h.md`, *bridge_module_config_t*.
A module can always declare, read and write a component of its own namespace.
For a component of another namespace, it needs a grant: the name of the component in `read` or `write` of its config.
`read` lets the module declare the component and read it. `write` also lets it write, attach and detach it.

Bridge checks a grant when a module declares a type, registers a system or an observer, and calls `attach` or `detach`.

A module can destroy an entity that carries a component that it can write, or that carries nothing: *destroy*.
An id that `spawn` has not handed out yet is no entity: the entity index does not show it, and no module can destroy it.
The terms of the system that runs bound what it reads and writes in place: *Access*.
The memory does not enforce a grant: a module can write what it reads. That breaks a rule: *Rules*. The confinement does not catch it: `docs/extern/bridge.h.md`, *Trust and isolation*.

## add_system

`add_system` registers a system: a query, a function, a phase, and the systems that run before it.
It gets `at`: where a `bridge_system_statement_t` is, in the scratch arena. It gives the slot of the system.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_system_statement_t)`: *The size of a struct*. |
| `name` | Where the name of the system is, in the scratch arena. The module exports a function of that name. |
| `name_len` | How many bytes the name has: 1 to 127. |
| `phase` | Where the name of the phase of the system is, in the scratch arena. |
| `phase_len` | How many bytes the name of the phase has. |
| `terms` | Where the terms of the query are, in the scratch arena: `term_count` items of `bridge_term_t`. |
| `term_count` | How many terms the query has. |
| `changes` | Where the slots of the components that the system attaches or detaches are: `change_count` items of `uint32_t`. |
| `change_count` | How many slots `changes` holds. |
| `before` | Where the slots of the systems that run before this one are, in the scratch arena: `before_count` items of `uint32_t`. |
| `before_count` | How many slots `before` holds. |
| `idle` | Whether the system runs in a phase where it has no row to walk: an item of `enum bridge_idle`. |
| `run` | Whether the system runs with others, or alone: an item of `enum bridge_run`. |

The name of a phase is the name that the module uses: `docs/extern/bridge.h.md`, *bridge_phase_name_t*.
A system with no term runs one time in each run of its phase.

| Item | Meaning |
| --- | --- |
| `BRIDGE_IDLE_RUN` | The system runs in each run of its phase. |
| `BRIDGE_IDLE_SKIP` | The system runs only when the tables of its spans hold a row. A term of `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR` must select them. |

Zero in `idle` is unset, and `add_system` refuses it, as each value that is not an item.
A system that skips needs a term that selects its rows: a term of `BRIDGE_AND`, `BRIDGE_OR` or `BRIDGE_CHANGED`. Else `add_system` refuses the skip.
Rows change only at a barrier or an apply, so a skip holds until the next one. Each run of the phase tests it again, and so does each level after an exclusive system.

A table of a sparse set counts as a table. A toggle with each row off still counts its rows: the bits are the module's to test.
A skipped system gets no turn and no call. Its failures, its writes and its profile do not count the phase.
Choose `BRIDGE_IDLE_RUN` where the system does more than walk, for example spawns the first entity.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A run when each of several queries has an entity, or any of them, as Unity does | A system has one query, so all and any are the same: Minimal. | A system gets more than one query. |
| Run conditions, states, a rate and a fixed step, as Bevy, Unity, flecs and Mass give them | The host calls each phase at its own rate, a fixed step too. A system tests a singleton of state, and returns: Minimal. | Those calls with nothing to do show in a profile. |
| One run of one system outside its phase | A system runs in its phase, where the scheduler orders it against the others: Deterministic. A host that does not call the phase pauses each system of it. | A tool must run one system alone. |

| Item | Meaning |
| --- | --- |
| `BRIDGE_RUN_SHARED` | The system runs with each system that it does not conflict with: *Conflicts*. |
| `BRIDGE_RUN_EXCLUSIVE` | The system runs alone, between two barriers, and each of its changes applies at its call. |
| `BRIDGE_RUN_SPLIT` | The system runs as `BRIDGE_RUN_SHARED` does, in `split` slices of each table, which run at once: *A split system*. |
| `BRIDGE_RUN_PINNED` | The system runs as `BRIDGE_RUN_SHARED` does, but on the thread that loaded its module: *A pinned system*. |

Zero in `run` is unset, and `add_system` refuses it, as each value that is not an item.
Each other system of the phase then needs an order against it, as for a conflict.
So the exclusive system runs by itself, and these orders place it in the phase.
It runs on the thread that called Bridge, since the apply of a change can write a record.

A barrier runs right before an exclusive system, and another right after it.
So it reads each change of the systems before it, and the systems after it read its changes.
Each of the two barriers runs the observers that its changes trigger, as the barrier after a phase does.

Each of the two barriers counts in `barriers` of the header, also with nothing to apply. So a phase with an exclusive system makes three barriers, and a phase without one makes one.
A barrier with nothing to apply still drains the logs and settles the failures of the modules that ran. Choose `BRIDGE_RUN_SHARED` where no later system of the phase needs the changes.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A skip of a barrier around an exclusive system that has nothing to apply | Each phase then counts the same barriers, and each barrier drains the logs and settles the failures: Explicit, Scalable. | A measure where the barriers around exclusive systems with no change cost more than the work of the round. |
| A point that the scheduler adds between two systems to apply their changes, as `auto_insert_apply_deferred` of Bevy | Bridge applies at the barrier after each phase: Fast. A system that must see a change at once states `BRIDGE_RUN_EXCLUSIVE`: Explicit. | A phase holds many chains of systems, and each must see the changes of the one before it. |
| A change that waits for a later tick, as `DelayedCommands` of Bevy | A module keeps the due tick in a component, and its system acts at that tick: Deterministic, Modular. | Many modules keep due ticks, and their tests show in a profile. |

### A split system

A system of `BRIDGE_RUN_SPLIT` runs as `split` calls, the slices, at the same time.
The code of the module keeps these rules:

- In a table of `n` rows, the first row of slice `i` is `n * i / split`, and its end is `n * (i + 1) / split`. Compute each product in 64 bits, and round each quotient down.
- A slice changes in place only the rows that it walks. Of the other rows, it reads only the types that the system never writes.
- No slice changes a singleton or a kept cell in place. It attaches the value, and Bridge applies the attaches of the slices in slice order.
- With a `split` above 1, a call of `alloc` or `find` from the system fails it: the entry refuses the call.
- Bridge runs slice 0 in the instance of the module, and each other slice in the worker of its number. No worker calls `init`.
- On a backend that copies, each worker begins as a copy of the own memory of the instance, made after `init` and after each `reload`. Later changes of that memory do not reach it.
- On a backend whose instances share their globals, the slices share that memory. So on each backend, keep the state of the module in the world: *The state of a module*.
- BB-Native up to v0.19.0 and BB-Wasm up to v0.22.0 change a bit of a toggle as a part of a word of 64 rows. Row `r` is in word `r / 64`.
  When 2 slices turn rows of the same word on or off, one of the writes can be lost. With these versions, a system that can do so does not split.
- A native split system changes no global variable of its module. Its slices see the same globals at the same time, so such a change is a race.

### A pinned system

Choose `BRIDGE_RUN_PINNED` for code that only one thread may call, for example a call into a window or a device of the platform.
It conflicts with the same systems as a shared system, and has the same barriers. Only its thread differs.
The thread of the caller of `bridge_run_phase` runs it, and the other threads of the pool run the other systems beside it.
The other systems of its module in its level run on that thread too, as the instance of a module runs on one thread.
The workers of a split module run the other slices on the pool.

The host then keeps to the thread of the module, as for a pinned module.
Bridge refuses a call from another thread with a record, as for a pinned module: `docs/extern/bridge.h.md`, *A pinned module*.
The key `pinned` holds the whole module to its thread: each system, each observer and each slice.
`BRIDGE_RUN_PINNED` holds only the job of the system. The other jobs of the module and its slices run on any thread of the pool.
An observer runs at a barrier, on the thread of the caller, so `run` changes nothing for it.

### An apply

In an exclusive system, each `destroy`, `attach`, `detach`, `clone`, `resize` and `send` applies before the entry returns.
An apply is the part of a barrier that changes the storage, sets ids aside and writes the views. So the next line of the system sees the change.
Where this document says that a barrier applies a change, an exclusive system reads the apply of its call.

An apply writes the spans, the cells, the row counts, the blocks and the entity index again, as a barrier does.
A change moves rows, and a table fills each hole with its last row.
So after each change, the module reads `at` of each query, the row counts and each cell again.
A walk of a table that a change moves reads that table again, or walks a list of ids that it kept.
A list block that a change freed is free at the next apply. Read the list again after each change.

If the spans have no room for what the queries match after a change, Bridge stops the module. The call goes on to its end.
Until then, each query with no room gives a `spans` of 0. The cells, the rows and the entity index stay right after each later change too.

An apply runs no observer, so no module code runs during the call.
The observers hear each change of the call at the barrier after the system, in the order of the changes.
An entity that changes two times in the call can come two times in the list of an observer.

An apply keeps the scratch arena, the log ring and `barriers` of the header. So an offset of the call stays good.
It turns no asked type into a slot: *find*. A fault that it finds counts at the barrier after the system.
`queued` gives 0 in an exclusive system, since nothing waits.

Each slot of `before` is a slot that `add_system` gave to an earlier system of the module, in the same phase: *Conflicts*.
`before` holds at most as many slots as the module has earlier systems. A slot can come two times.
If the count of a list is 0, Bridge does not read the address of the list.

`init`, `shutdown` and `reload` are reserved names. Each system and observer of a module has a different name.
The name of a system or of an observer has no `@` and no `:`, so that its full name has one meaning: `docs/extern/bridge.h.md`, *bridge_order_t*.

A system that attaches or detaches a component states it in `changes`.
An `attach` or a `detach` of a component that the system did not state fails its invocation.
No statement names `destroy`. A lifecycle call states nothing, since it runs alone.

## observe

`observe` registers an observer: a query, a function, and the events that it hears.
It gets `at`: where a `bridge_observer_statement_t` is, in the scratch arena. It gives the slot of the observer.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_observer_statement_t)`: *The size of a struct*. |
| `name` | Where the name of the observer is, in the scratch arena. The module exports a function of that name. |
| `name_len` | How many bytes the name has: 1 to 127. |
| `events` | The events that the observer hears: a mask of items of `enum bridge_event`. |
| `terms` | Where the terms of the query are, in the scratch arena: `term_count` items of `bridge_term_t`. |
| `term_count` | How many terms the query has: one at least. |
| `changes` | Where the slots of the components that the observer attaches or detaches are: `change_count` items of `uint32_t`. |
| `change_count` | How many slots `changes` holds. |
| `before` | Where the slots of the observers that run before this one are, in the scratch arena: `before_count` items of `uint32_t`. |
| `before_count` | How many slots `before` holds. |

An observer has no phase: it runs at the barrier that applied its trigger, after the barrier wrote the spans.
Each slot of `before` is a slot that `observe` gave to an earlier observer of the module: *Conflicts*.
`before` holds at most as many slots as the module has earlier observers. A slot can come two times.
If the count of a list is 0, Bridge does not read the address of the list.
`enum bridge_event` tells what a barrier made of an entity, against the terms of the observer:

| Item | The entity |
| --- | --- |
| `BRIDGE_ON_ENTER` | Did not match the terms, and now matches them. |
| `BRIDGE_ON_ATTACH` | Matches the terms, and the barrier applied an attach of one of them. |
| `BRIDGE_ON_LEAVE` | Matched the terms, and no longer matches them, or was destroyed and is no husk that matches them. |
| `BRIDGE_ON_MESSAGE` | Is none: the barrier applied a `send` of the type of the term. This event is heard alone: *send*. |

An observer of A and not B hears an entity with A enter when a module detaches B, and leave when a module attaches B.
A write in place raises no event. To have a new value heard, attach it.
An entity that a phase made and destroyed raises nothing, unless it stays as a husk: *A husk*.
An entity that loses a component and gets it again in one phase raises `BRIDGE_ON_ATTACH`, since it carries a new value.
A detach of what is not there, and a change of a dead id, raise nothing.

A cascade takes its entities after the barrier applied the changes: *References*. So an entity that the barrier changes and a cascade then destroys can come two times in the list.
The first trigger has the events of the change. The second has `BRIDGE_ON_LEAVE`, if the entity matched the terms after the change. This holds too for an entity that the same phase made.

An unload removes the components of a module one at a time. So an entity with 2 of them can come one time for each, with the events of that step.
Two triggers of one entity with no other between them are one trigger, with the events of both.

`observers` of the header is where the observer slots begin: a `bridge_list_t` for each slot.

| Field | Content |
| --- | --- |
| `count` | How many items of `bridge_trigger_t` the observer has at this barrier. |
| `at` | Where the first item is, in the private memory. |

Each `bridge_trigger_t` is one entity that triggered the observer. An observer of `BRIDGE_ON_MESSAGE` has values in place of triggers: *send*.

| Field | Content |
| --- | --- |
| `id` | The id of the entity. It is 0 for a singleton. |
| `events` | Each event that holds for the entity at this barrier: a mask of items of `enum bridge_event`. |
| `removed` | With `BRIDGE_ON_LEAVE`, where the values that the entity held lie, in the private memory: *Removed values*. Else 0. |

Bridge calls an observer one time at a barrier, and only if its list is not empty.
An observer reads ids, and not rows: *bridge_entity_t*. An id that names nothing was destroyed.
What an observer queues applies at the next barrier. Thus a chain of three observers takes three barriers.
A list that does not fit in the span region of the module stops the module.

### Removed values

A trigger of `BRIDGE_ON_LEAVE` carries the value of each term, as the entity held it at the start of the barrier.
So an observer reads what a detach or a destroy took, for example to release what the value names.

At `removed` lie a mask, then the values. The mask has a bit for each term, in 64-bit words: one word for each 64 terms.
A set bit tells that the entity had a value of that term. The bit of a term of `BRIDGE_NOT` is 0.

Each term follows, in order, from a multiple of 8, with the bytes of its type.
Bytes of a term with no value are zero. A tag, and a term of `BRIDGE_NOT` or `BRIDGE_TARGET_NOT`, take no bytes.

The record of each trigger comes after all the triggers of the list, and the spans of the module must hold both.
A list with its records that outgrows them stops the module, as a list alone does.
A list or a string in a value keeps its count, with `at` 0. The cells of the entity are gone, so the copy has no items.
The values are a copy. A write to them changes nothing in the world.

If a cascade destroys an entity that the same barrier changed, the record holds the values that the change left.
A holder that stayed for want of room holds 0 for each name of a field of clear that went at an earlier barrier.

An unload takes its components away one after another, and then the ids that Bridge held ready for the module.
Each of these steps counts as a barrier here: a record holds the value from the start of the step that took it.
An entity that has no room to become a husk loses the component of a delete in a second step, after the others are destroyed.
So the record of that entity holds 0 in each field of `bridge_ref_clear_t` that named one of the others.

## bridge_term_t

A term is one component that a query asks for: a `bridge_term_t`.

| Field | Content |
| --- | --- |
| `slot` | The slot of the component, as `declare` gave it. |
| `access` | Whether the system reads or writes the component: an item of `enum bridge_access`. |
| `oper` | How the term matches: an item of `enum bridge_oper`. |
| `field` | For a target term, which reference it follows: *Target terms*. 0 for each other term. |

| Item | Meaning |
| --- | --- |
| `BRIDGE_READ` | The system reads the component. |
| `BRIDGE_WRITE` | The system writes the component. The module needs a grant to write it. |
| `BRIDGE_AND` | The entity must carry the component. |
| `BRIDGE_NOT` | The entity must not carry the component. |
| `BRIDGE_OPTIONAL` | The entity can carry the component. |
| `BRIDGE_CHANGED` | The entity must carry the component, and its column changed since the last run of the system: *Changed columns*. |
| `BRIDGE_OR` | The entity must carry one component at least of its group: *Groups*. |
| `BRIDGE_TARGET_AND` | The entity that a reference of the entity names must carry the component: *Target terms*. |
| `BRIDGE_TARGET_NOT` | The entity that a reference of the entity names must not carry the component, or there is none: *Target terms*. |

Zero in `access` or `oper` is unset. Bridge refuses it, and each value that is not an item.
The scheduler reads `access` to know which systems can run at the same time. Nothing else reads it.
Each term other than a target term is a component that the matched entity itself carries.

A system walks the rows of tables, or the entries of one sparse set.

- A term of `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR` of a table or a toggle makes the walk one of tables.
- Else, when the first term of a sparse set that selects is of `BRIDGE_CHANGED`, it leads: its set is the one span.
- Else the smallest set of the terms of `BRIDGE_AND` leads, chosen again at each barrier. The earliest term wins a tie.
- Each other term of a sparse set is a test of each row, by its kept cell: not 0 for `BRIDGE_AND`, 0 for `BRIDGE_NOT`.
- When a set leads, a `BRIDGE_NOT` of a table or a toggle is a test of each row too. `column_base` answers it for the table of the entity.
- Only the term that leads can be a term of `BRIDGE_CHANGED` of a sparse set.
- A singleton or a direct-indexed component has terms of `BRIDGE_OPTIONAL` only. The load refuses each other term of them, also of `BRIDGE_CHANGED`: *A term*.

The module, or the walk of its SDK, runs the tests of the rows, as it tests the bits of a toggle. Bridge does not.
Since the lead moves, the walk tests each term of `BRIDGE_AND` of a set, the one that leads included: its test always passes.

A set with no entry at all yields no span.
`BRIDGE_IDLE_SKIP` counts the rows of the spans, before those tests.
Bridge refuses another term at `add_system`, by its number. An observer walks nothing, thus these rules do not apply to it.

In a walk of tables, a component of a sparse set has a base of 0. The module reaches it by the id of the row, through its kept cell.
A query whose terms are all of `BRIDGE_OPTIONAL` matches each table of an archetype, and its walk reads each one.
It matches no table of a sparse set. Thus it never meets an entity that carries only components of sparse sets, since that entity is in no table.

### Groups

Terms of `BRIDGE_OR` that follow one another are a group. A term of another operator ends it, and a query can hold more groups.
The query matches a table that holds a member of each group, if its other terms hold too. The test runs once, as storage makes the table.

- A group has two members at least. A group of one is refused, since `BRIDGE_AND` states it.
- Each member is a component of a table or a toggle, for a system and for an observer.
- The module finds which members a table carries by their cells in `column_base`. A member that the table lacks has 0.
- For the scheduler, each member is touched with its access, in each table.
- An entity enters an observer with its first member, and leaves it with its last one. A swap of members in one barrier raises `BRIDGE_ON_ATTACH` alone.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A union of whole queries, as `AddAdditionalQuery` of Unity | A system has one query, and a group joins single types. Two queries are two systems: Minimal. | Systems hold two queries or more. |
| `OrFrom`, `AndFrom` and `NotFrom` of flecs, over the components of a type | A term names one type, so a query states each type it reads: Explicit. | A query must follow a list of types that changes after the load. |
| A normal form of the access, and a proof that two queries share no entity, as Bevy keeps them | Each member counts as touched in each table, so two systems with one member type in common never run at once: Minimal. | A measure finds that this order costs more than the proof would. |

### Changed columns

A term of `BRIDGE_CHANGED` needs `track_changes` of the deployment: `docs/extern/bridge.h.md`, *track_changes*.
Each column of each table holds the tick of its last change.
A tick counts the levels of systems, the barriers and the toggles that the host turns.

- A system that ran gives the number to each column that a term of `BRIDGE_WRITE` names, in each table of its spans. It does so also when it wrote no value.
- A write term of `BRIDGE_TARGET_AND`, or of a table in a walk of a sparse set, writes tables that are in no span. The system gives the number to its column in each table. When its terms match no table, it gives none.
- A change of an exclusive system can move a row that it wrote to a table off its walk. After such a change, each write term gives the number to its column in each table.
- An attach marks the column that receives its value. A detach and a destroy give no number.
- A row that moves gives the column where it arrives the larger of the two numbers.
- A table of a sparse set has the column of its component, which an attach and a write term mark too.

Just before such a system runs, Bridge writes in its query slot only the tables whose filtered columns changed since its last run.
Thus each such system sees each change once, at its first run after the change, in any order of the systems.
A system that runs after a writer in its phase sees the writes of this run. One that runs before the writer sees them later.

At the first run, after a reload, and after more than 1073741824 ticks with no run, the slot holds each table that the terms match. They are fewer or the same, so `at` does not move.
Like `Changed` of Bevy, the next run of a system skips what it wrote. Each other such system sees it once.

In an exclusive system, an apply in the call gives the tick of the call, and Bridge filters the slot again. The system sees the change in that call.
`BRIDGE_IDLE_SKIP` reads the tables before the filter: a system with no changed table runs, and walks no span.
An observer hears no write in place, so `observe` refuses a term of `BRIDGE_CHANGED`.

A level of the scheduler runs its systems at once, so it takes one tick, where Bevy takes one for each system.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A count of barriers as the number of a column | A filter after a writer in its phase misses each change of a writer that runs each frame: Explicit. | No phase holds a filter after a writer of its type. |
| The marks of a phase, given after the phase | A filter after a writer sees the change a frame late, by the order of the systems: Explicit. | The systems of a level must see their changes only at the end of the phase. |
| A filter of structural change, as the order version of Unity, the counters of flecs and `ChunkSerialModificationNumber` of Mass | An observer hears each entity that enters its terms, gets an attach of a term, or leaves them, as `BRIDGE_ON_ENTER`, `BRIDGE_ON_ATTACH` and `BRIDGE_ON_LEAVE` tell: Minimal. | A system must skip each table whose rows did not move, and an observer costs more than a number for each table. |
| `set_if_neq` and `bypass_change_detection` of Bevy | A mark comes from the write term of a system that ran, so a compare of values saves no mark. A write with no mark would hide it from each filter: Explicit. | A mark for each row, which a compare could then save. |
| `Added` and `Spawned` of Bevy, as a term | An observer of `BRIDGE_ON_ATTACH` hears each attach of a type that a term of it names, other than a term of `BRIDGE_NOT`. The entity must match the terms after the barrier. An attach also marks its column: Minimal. | One span must hold just the rows added since the last run of a system, and an observer list costs more. |

## Target terms

A target term tests the entity that a reference names: an item whose owner is a player, for example.

It follows the nearest term before it that is no target term. That term must be of `BRIDGE_AND`.
`field` numbers the reference to follow, among the references of that type that clear or cascade, from 0, in the order of the descriptor.
Structs and arrays are flattened in that order. A field that keeps is never followed: a system can write it in place.

A field of 0 names nothing, and neither does an id whose entity is gone.
So `BRIDGE_TARGET_AND` fails there, and `BRIDGE_TARGET_NOT` passes.
A target term of a singleton never passes `BRIDGE_TARGET_AND`, since a singleton is on no entity.

A system with a target term walks no span. At each barrier, Bridge lists the ids that pass each term, 8 bytes each:

- the tables of the walk, or the smallest set that leads;
- each other term of a sparse set;
- in a walk of a set, the absence of a table type or a toggle;
- each target term.

Its query slot then holds how many ids there are in `spans`, and where they begin in `at`. The list is good until the next barrier.
Bridge tests no toggle bit, of the walked entity or of the target. A system writes bits between barriers.
The module reaches each entity by the entity index, as an observer reaches the entities of its list.

`BRIDGE_IDLE_SKIP` skips the system while its list is empty.
A system with a target term has no term of `BRIDGE_CHANGED`, and an observer has no target term.
Bridge writes the list past the spans, beside the observer lists. When it overflows, Bridge stops the module.

For the schedule, a term of `BRIDGE_TARGET_AND` touches its component with its access, as each term does. A term of `BRIDGE_TARGET_NOT` touches nothing, as `BRIDGE_NOT`.
Two target terms of one field after one walked term test one target. So a query tests several components of that target, as a variable of flecs does.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A walk up to a root, as `up` of flecs | A walk of each level for each row, at each barrier, grows with the depth: Fast. A hierarchy module copies to a child what it needs of its parent. | A project must test a component at any depth, and those copies cost more than the walk. |
| A second hop: a term that follows a field of the target | It is a walk of two levels, as `up` is: Fast. | The condition of a walk up to a root. |
| A term on the value of a reference field, as flecs gives it | Such a term tests each row at each round: Scalable, Minimal. A target term follows the reference instead. | A query must match on the id itself, and a target term cannot state it. |

## Conflicts

Two systems conflict when one writes a component that the other reads or writes, as their terms tell.
They also conflict when both attach or detach one component, as their changes tell.
A term of `BRIDGE_NOT` touches nothing.
Systems of different modules that do not conflict can run at the same time. Systems that conflict never do.

Two systems of one module that conflict in one phase need an order that their module states in `before`.
Without it, the load fails, also if a pair of the deployment orders them.
`before` makes chains: if `c` names `b`, and `b` names `a`, then `a` runs before `c`.

Two systems of different modules that conflict in one phase need a pair of the deployment, or a chain of pairs: `docs/extern/bridge.h.md`, *bridge_order_t*.
Else the load that brings the second one fails. `before` does not order such a conflict.
Two observers that conflict at the barrier follow the same rules.
A system that states `BRIDGE_RUN_EXCLUSIVE` conflicts with every system of its phase: *add_system*.

In one phase, an order that `before` or a pair states always holds, also between two systems that do not conflict.
If the pairs and `before` make a cycle, the load or the reload that closes it fails.
In the schedule, `before` and the pairs make chains together.
An unload can take such a chain away, but never the order of two systems that conflict.
A barrier applies the changes in the order that the systems ran. Of two attaches of one component to one entity, the later stays.

## Access

A system reads and writes in place only the types that its terms name, as the scheduler ordered it by them.
Bridge keeps a row for each system and each observer of a module, after `owned` in the private memory.
Each row holds a byte per declared type, by slot:

| Byte | Meaning |
| --- | --- |
| 0 | The system has no term of the type, or only a term of `BRIDGE_NOT`. It reads and writes nothing of it. |
| `BRIDGE_READ` | The system reads the type in place. |
| `BRIDGE_WRITE` | The system reads and writes the type in place. |

During the call of a system, `access` of the header points at its row.
A backend checks each read and write of a value or a toggle bit against that row. It traps a call that reaches past it.
A walk of a column through the spans of a query is the fast path. The terms of the query bound it, so it checks no single access.

While no system runs, `access` is 0, and only the grant counts: `init`, `reload` and `shutdown` run alone.
Thus in these calls a module may touch any type of its own namespace or of a grant. No other system runs, so no order is at stake.

So the rows take the declared types times the systems and observers, in bytes.
Each world lays the rows, and no key of the deployment turns the check off.
A write in place that no term states would escape the scheduler, and race with another system.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A key that turns the check off | A deployment with the check off trusts each mod. The check costs about 0.5 ns for each GET and 0.9 ns for each SET in BB-Native, and nothing for a walk of a span. | A profile shows the rows or the check as a cost that a deployment must drop. |

## The span region

Bridge lays the span region of a module in one order, and a backend can rely on it to bound each region.
`queries`, `observers`, `column_base`, `kept`, `stride`, `write`, `kind`, `lists` and `owned` of the header give where each region begins.
Each region ends where the next one begins:

| Region | Where it begins | Its bytes |
| --- | --- | --- |
| The query slots | `queries`, the start of the span region | 8 for each system: `bridge_query_t` |
| The observer slots | `observers` = `queries` + 8 times systems | 8 for each observer: `bridge_list_t` |
| `column_base` | `observers` + 8 times observers | 4 times `types` times `tables` |
| `kept` | `column_base` + 4 times `types` times `tables` | 4 times `types` |
| `stride` | `kept` + 4 times `types` | 4 times `types` |
| `write` | `stride` + 4 times `types` | 4 times `types` |
| `kind` | `write` + 4 times `types` | 4 times `types` |
| `lists` | `kind` + 4 times `types` | 4 times `types` |
| `owned` | `lists` + 4 times `types` | 4 + 8 times `BRIDGE_OWNED_CAP` |
| The rows of access | `owned` + 4 + 8 times `BRIDGE_OWNED_CAP` | `types` for each system and each observer: *Access* |
| The spans and the lists | After the rows of access, at a multiple of 8 | What the queries and the observers match |

The systems and the observers count the slots that `add_system` and `observe` gave.
So a query slot `q` is good while `queries` + 8 times (`q` + 1) is at most `observers`.
An observer slot is good while its end is at most `column_base`.
The row of access of system `s` begins at `owned` + 4 + 8 times `BRIDGE_OWNED_CAP` + `s` times `types`. The rows of the observers follow those of the systems.
A load and a reload lay the region again, so the offsets hold from one barrier to the next.

Bridge also writes the region just before each `shutdown` of a module that saw a barrier, so the module reads the offsets again there.
Then the queries, the columns and the entity index give the rows of that moment, and `holders` counts them.

The `shutdown` of a new instance runs too if its load or its reload fails later. The `shutdown` of that instance finds the view of a world with no entity.
`tables` is 1 and `entities` is 0. Each query has 0 spans, each list of an observer has the count 0, and each cell of `column_base` and of `kept` is 0.

`owned` holds the ranges of the instance, as after a barrier.
Each slot is inside its region, so a module reads it as in each other `shutdown`, and finds 0 rows.
An id that the module kept from before names nothing there, since no index is below `entities`. `holders` gives 0.

## Spans

At each barrier, Bridge writes into the private memory a span for each table that a query matches.
A span stays good until the next barrier, and it does not change before then. In an exclusive system, it stays good until the next change: *An apply*.
`queries` of the header is where the query slots begin: a `bridge_query_t` for each slot of a system.

| Field | Content |
| --- | --- |
| `spans` | How many spans the query has: how many tables it matches. |
| `at` | Where the first span is, in the private memory. The spans follow one another. |

Bridge does not read a slot back.
A module that writes a slot changes only what it reads.

A span has `BRIDGE_SPAN_SIZE` bytes, which is 4: a `uint32_t`, the id of one table that the query matches.
The spans of a query come in the order of their table ids, as the tables that a host reads. A module may rely on this order.
A new table can take the id of a table that Bridge freed, so the order tells nothing of the age of a table.
The table directory holds the row count of each table: `rows` of the header, in the shared memory.
So a barrier writes a row count once for all modules, and a change of rows writes no span.

A span no longer holds a column. A module names a cell, and the capability table bounds the access.

To read a component of a row, name its slot, the table and the row, and the offset in the cell.
The cell is at `column_base[table * types + slot]` plus `row` times `stride[slot]`, plus the offset.
`blocks` gives the id of a row: the id of row `r` of table `T` is at `blocks[T]` plus `r` times 8.
A query whose one selecting term is a sparse set has one span: its rows are the entities of the set.

```pseudo
FOR s <- 0 TO query.spans - 1
   span <- query.at + s * BRIDGE_SPAN_SIZE
   table <- read_u32(span)
   count <- read_shared_u32(rows + table * 4)
   base <- column_base[table * types + slot]
   IF base <> 0 THEN
      FOR r <- 0 TO count - 1
         CALL use_value(base + r * stride[slot])
      NEXT r
   ENDIF
NEXT s
```

A barrier writes the spans of a query only when its tables changed. The first barrier after the load of a module writes all of its spans.
A barrier can move the spans of any query, so a module reads `at` of a query again after each barrier.
Rows and blocks stay the same until the next barrier, as the spans do.

`column_base` of the header is where a `uint32_t` for each table and each declared type begins.
The cell of table `T` and slot `s` is at `column_base + 4 * (T * types + s)`.
It holds where the column of the type is in that table: 0 if the table does not carry it.
It holds `BRIDGE_CARRIED` for a plain tag. A kept table, which has no columns, holds `BRIDGE_EMPTY_COLUMN` for each other type that it carries.

`stride` holds the size of each type. `rows` and `blocks` hold the row count and the block of each table, in the shared memory.
`write` tells whether the module can write a type, and `kind` gives its storage layout.
`kept` of the header is where a `uint32_t` for each declared type begins: *Storage layouts*. It is 0 for a type of a table.

## bridge_entity_t

An entity is an id: a `uint64_t` with an index in its low 32 bits and a generation in its high 32 bits.
An id outlives the row behind it, and a row does not outlive a barrier.
A new entity can take the index of a destroyed one, with another generation. Thus the old id names nothing.
A husk keeps its index and its generation until it goes: *destroy*, *A husk*.
`entity_index` of the header is where the entity index is, in the shared memory: `entities` items of `bridge_entity_t`.

| Field | Content |
| --- | --- |
| `table` | The table of the entity. 0 is no table: the entity carries no component of a table. |
| `row` | The row of the entity in its table. |
| `generation` | The generation of the entity that has this index. |

This function finds the value of a component of an entity, or 0:

```pseudo
FUNCTION find_value(id : U64, slot : U32) RETURNS U32
   DECLARE record : bridge_entity_t
   DECLARE base : U32
   IF id MOD 4294967296 >= entities THEN
      RETURN 0
   ENDIF
   record <- entity_index[id MOD 4294967296]
   IF record.generation <> id DIV 4294967296 OR record.table >= tables THEN
      RETURN 0
   ENDIF
   base <- column_base[record.table * types + slot]
   IF base = 0 THEN
      RETURN 0
   ENDIF
   RETURN base + record.row * stride[slot]
ENDFUNCTION
```

A module can hold any id: from a save, from another module, or from the instance before it. So the test of the index comes first.

A generation that is different tells that the entity is dead. A base of 0 tells that the entity does not carry the component.
For a sparse set and a direct-indexed type, make the same 2 tests of the id, and then read its cell: *Storage layouts*.

To follow a reference costs two loads. For a relation that a system walks in each phase, use a query.
The entity index is a copy that Bridge writes and does not read.
A module that writes over it misleads the modules that read it, and changes nothing else.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A layout of the id that a project chooses, as `entt_traits` of EnTT | The index of 32 bits and the generation of 32 bits are a fixed contract of each module, backend and host: Modular, Portable. | A world must hold more entities than an index of 32 bits can name. |

## spawn

`spawn` gives the id of a new entity at once. The entity has no component until a barrier applies an attach to it.
The id comes from a block that a barrier set aside for the module: `spawns` of its config.
Thus a system can use the new id at once, for example in the value of a component that it attaches to another entity.

`spawn` refuses the call when the module states `BRIDGE_NONE` for `spawns`, when the block is used up, and when the world has no more entities.
A query can match the new entity from the next barrier on, or from the apply of its attach in an exclusive system.
The entity index shows it from that barrier on too. Before it, the generation there does not match the id.

## destroy

`destroy` queues the destruction of the entity `id`. The barrier destroys it, with each component on it.
A component of `BRIDGE_ON_DESTROY_KEEP` stays, and keeps the entity as a husk: *A husk*.
A destroyed entity stays readable for the rest of the phase. In an exclusive system, it goes at the call: *An apply*.

The module must be able to write a component that the entity carries, or the entity must carry nothing.
The barrier checks it against what the entity carried before that barrier.
An id that a module holds and that `spawn` has not handed out yet cannot be destroyed.
Else the entity stays as it was, a record counts it, and the module fails at that barrier: `docs/extern/bridge.h.md`, *Failures*.
A destroy of a dead id is nothing, and the record of the barrier counts it with the attaches and detaches: *attach and detach*.

### A husk

A husk is an entity that a destroy left with its components of `BRIDGE_ON_DESTROY_KEEP`, and nothing else.
Only a module that can write a component that it keeps can change it.
Thus a module can release what it holds for an entity, after the app destroyed the entity.

- The barrier of the destroy removes each other component. An observer hears `BRIDGE_ON_LEAVE` when the husk no longer matches its terms, and `BRIDGE_ON_ENTER` when the husk matches them and the entity did not.
- The id names the husk, but only for its components of `BRIDGE_ON_DESTROY_KEEP`. The id stays good, since the husk keeps its generation.
- An attach to a husk, and a destroy of a husk, is nothing, as for a dead id.
- A module that can write a component that the husk carries can detach it.
- The barrier that applies the detach of the last component of the husk destroys the husk. Then a new entity can take its index.
- A query that names a component that the husk carries finds the husk. A query of the other components does not, since the husk carries nothing else.
- A husk counts among the entities of the world until it goes.
- The barrier moves what the husk keeps to another table. Thus a destroy needs room in `tables` and `columns`: `docs/extern/bridge.h.md`, *Running out*.

## attach and detach

`attach` queues a component for an entity, with its value. `id` is the entity, and `slot` is the component.
`ptr` is where the value is, in the scratch arena: as many bytes as the type has. Bridge copies the value during the call.

`BRIDGE_ZEROED` as `ptr` asks for a value of zeros. A tag takes only `BRIDGE_ZEROED`.
An attach of a component that the entity carries writes its new value.

`detach` queues the removal of the component `slot` from the entity `id`.
A detach of what the entity does not carry is nothing.
An attach or a detach of an id that `spawn` has not handed out yet fails the module at the barrier.
The module never had that id.

An attach or a detach of a dead id is nothing.
Such an id names no live entity: the entity was destroyed, the id has another generation, or the id is past the index.
The barrier then writes a `BRIDGE_WARN` record for each module with such edits, and counts them.

For each of the two, `id` is 0 for a singleton, and not 0 for each other component.
The module needs a grant to write the component, and the system that runs must state it in its `changes`.

## alloc

`alloc` gives `len` bytes of the persistent arena, from the share of the module: `persistent` of its config.
It gives their offset into the shared memory. Bridge rounds `len` up to a multiple of 8.
The bytes are zero, whoever had them before: another module, or a load that failed. So each peer starts from the same bytes.

Nothing frees the bytes while the module is loaded, and an offset into the share is good only while the module is loaded.
The arena holds what the module keeps for itself. A component keeps a list or a string in the heap instead: *Lists*.

A system of `BRIDGE_RUN_SPLIT` in more than one slice cannot call `alloc`, since its slices run at once. The call fails the system.

## Lists

A component keeps a list of any length in a list field.
`BRIDGE_LIST(T, N) name;` makes the field: a head of type `bridge_items_t`, followed by room for `N` items of type `T` in the row.
Its descriptor is the text that the macro expands to: `struct { bridge_items_t head; T items[N]; } name;`.
`N` is 1 to 16777216. An item is of a type that a field can be, but no string, list or reference.

| Field | Content |
| --- | --- |
| `at` | In a row, 0: Bridge writes it, and never reads it. In a value that a module or the host hands over, where the items are: *The hand-over*. |
| `count` | How many items the list holds. A system that writes the type writes it in place. |

A string is a list of bytes whose room in the row is 0. `bridge_text_t` has the same two fields, with `len` in place of `count`.
A field can have this type in each namespace, and no module declares it.
The heap is `[budget] heap` of the deployment: `docs/extern/bridge.h.md`, *The heap*.
With a heap of `BRIDGE_NONE`, `declare` refuses each type that holds a list or a string.

Each list owns its items, so no two rows share them. Bridge places, moves, copies and frees them, and no module frees them.

- An `attach` hands over the items: *The hand-over*.
- At the barrier, a list of `N` items or fewer goes in the row. A longer list takes a block of the heap with room for `count` items.
- The clones of a barrier take their blocks first. Then the attaches and the resizes take theirs in the turns of the calls that asked them. So a list gets the same block on 1 thread or on many: Deterministic.
- An attach over a value, a `detach` and a `destroy` free its blocks at their barrier, once its observers ran. So a reader in a phase never sees a block freed under it. An exclusive system reads its lists again after each change: *An apply*.
- A `clone` gives the copy blocks of its own, with the same items.
- An unload frees the blocks of the rows that go, and a row that stays keeps them.

A system that writes the type changes the items and `count` in place, up to the room of the cell. For more room, it calls `resize`.
With the heap full, an attach or a clone gets an empty list, and a `resize` changes nothing.
Then the module fails at that barrier, and the record names `[budget] heap`: `docs/extern/bridge.h.md`, *Running out*.

At a reload, each list field of the type must stay, with its item type and `N`. New list fields and moved ones are fine.
The item type must keep its component layout. It can move to another storage layout, and an enum or a bitmask can get a constant more.

An array of strings, or of structs that hold a list or a string at any depth, must not get shorter. A field whose type is such a struct must stay. `losses` cannot accept the loss of a list.

A new list is empty in each row, and has the room `N` at once. It takes no room of the heap.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| An entry `free` of the module | It would make two rules of ownership. A forgotten call leaks, and a save, a clone and a reload could not tell which bytes are live: Explicit, Deterministic. | A list must outlive its field. |
| A default room, as the 128 bytes of Unity | A default would hide the size of a row: Explicit. | Most fields of the games state the same room. |
| A map or a set in a component, as `EcsMap` of flecs, `HashMap` and `HashSet` of Bevy, or an associative container of EnTT | A list field of pairs that the module keeps in the order of the keys gives a search. Its order does not depend on an address: Deterministic, Minimal. | A profile shows the search of a sorted list as a cost that matters, for example a list of many thousand keys. |
| A reference to a blob of shared data that does not change, as `BlobAssetReference` of Unity | Such data is a singleton, or an entity with list fields that other entities name by id: Minimal. | Many worlds must share one copy of the data, and a copy for each world costs too much memory. |

### The cells of a list

Where the items are, and their room, lie outside the row, in a cell that only a barrier writes.
So a module that writes its row reaches no block but its own.
At `declare`, a type with lists gets one block of the column region. `lists` of the header gives where it is, by slot:

| Part | Content |
| --- | --- |
| `bridge_list_record_t` | `count`: how many lists and strings the type holds. `cells`: where its cells begin, in the shared memory. |
| A `bridge_list_field_t` for each list | `field`: the offset of its head. `item`: the size of an item. `room`: `N`, the room in the row. `pad`: 0. |
| The cells | A `bridge_list_cell_t` for each list and each index of `[budget] entities`. A singleton has one row of cells. |

`bridge_list_cell_t` holds `at` and `room`. `at` is 0 while the items lie in the row, else where their block is in the heap. `room` is how many items fit there.
The cell of list `k` of entity index `e` is at `cells` + 8 times (`e` times `count` + `k`).
The index is the low 32 bits of the entity id, and 0 for a singleton. The cells stay put when rows move.

An accessor that reads list `field` of a coordinate takes these steps, and traps at each step that fails:

1. Bound the 8 bytes of the head at `field`, as for any read of a component.
2. Read the record of the slot from `lists`. Trap on 0.
3. Find `k`, the list whose `field` matches. Trap if none does.
4. Find the index of the entity. A table or a toggle reads the id from `blocks`. A direct-indexed type has it, and a singleton uses 0.
5. Read `at` and `room` from the cell of `k` and the index.
6. Read `count` from the row, and bound it by `room`.
7. With `at` at 0, the items follow the head in the row. Else trap unless `at` to `at` + `room` times `item` lies between `heap_lo` and `heap_hi`.

Native builds read lists through the same accessors, so one rule holds in both backends.

### The hand-over

A value that a module or the host hands over gives its items by `at` of its head: an attach, and an edit of `bridge_write`.
With `at` at 0, they are the items in the row. Else `at` is where `count` items lie: in the scratch arena for an attach, from the start of the value for the host.
`attach` copies them into its change. The barrier writes the cell, and writes `at` 0 in the row.

## resize

`resize` gives a list a room of another size. It gets `at`: where a `bridge_resize_t` is, in the scratch arena.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_resize_t)`: *The size of a struct*. |
| `slot` | The slot of the type. |
| `id` | The entity. A singleton has the id 0. |
| `field` | Where the list is in the type, in bytes: its `offsetof`. |
| `room` | How many items the new room holds. |

The barrier moves the items in the order of the queues, as it applies an attach. Until then the old room serves.
A room of more than `N` items is a block of the heap. A room of `N` or fewer puts the items back in the row. Thus a short list needs no block of the heap and no indirection: Fast, Minimal.

A buffer of Unity never moves back into its chunk. A list that stays in its block comes back if a profile shows the moves as a cost that matters.

A room below `count` keeps the first items, as many as fit.

A `resize` needs the grant and the `changes` of an `attach`, and an entity that holds the type at the barrier.
A `resize` of a dead id is nothing, and the record of the barrier counts it with the attaches and detaches: *attach and detach*.
A `resize` of an entity that a barrier cannot place counts in the record of the budget that it lacks, as an attach does.

## send

`send` sends a message: a value of a type that no entity carries, for observers to hear.
It gets `slot`, a type that the module declared with `BRIDGE_MESSAGE`, and `ptr`, where the value is in the scratch arena.
`BRIDGE_ZEROED` as `ptr` sends a value of zeros. A tag takes only `BRIDGE_ZEROED`.
A `send` needs the grant and the `changes` of an `attach`. It takes `BRIDGE_CHANGE_BYTES` of the size of the type: *bridge_header_t*.

The barrier applies each send in run order, with the other changes. So the order of the messages is the same at each run.
No observer hears a message at its send, as the dispatcher of EnTT holds its events until `update`.
It copies the value into the batch of the host, and lists it for each observer of the type.
A send past `[budget] messages` is not applied, as a change past `[budget] heap` is not: `docs/extern/bridge.h.md`, *The messages*.

A message type has no field of a list, of a string, or of a reference that clears or cascades.
No entity carries it, so `attach`, `detach` and `resize` refuse it. No system has a term of it.

Only an observer of `BRIDGE_ON_MESSAGE` reads it. That observer has one term: the type, with `BRIDGE_AND` and `BRIDGE_READ`.
Its list holds the values, in the order of the sends, and no `bridge_trigger_t`.
`at` is a multiple of 8, and value `k` begins at `at` plus `k` times the size of the type. `count` is how many came at this barrier.
The list takes room in the span region, and holds at most as many values as there would be triggers.

What the observer sends in turn is heard at the next barrier, as with each change of an observer.
The messages of a step stay until the first barrier after the next call of the host. Until then the host reads them: `bridge_read_messages`.
A host also sends with `bridge_write`: `BRIDGE_EDIT_SEND`.

State that must last past that barrier is a component on an entity.
A message has no target entity, as an event of Bevy, flecs or Mass can have. A field that keeps an id names the entity, and the observer reads it. Thus a target needs no API of its own: Minimal. A target comes back if an observer must hear only the messages of one entity.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Readers that pull with a cursor in their own phase | The host runs the phases in any order, so a reader that does not run loses messages or holds all of them. | A reader must read in its own phase, in parallel. |
| An entity for each message | Each message costs an entity and a change of its table. An entity stays the form for a message that must last past one barrier. | No game sends more than a few messages in a frame. |
| A reader that changes a message, as `MessageMutator` of Bevy | An observer of `BRIDGE_ON_MESSAGE` reads with `BRIDGE_READ` only. A reader that must change a message sends a new one, so each reader sees what was sent: Explicit, Deterministic. | Readers must change one message in a stated order, and a new message for each change costs too much. |
| Queues by name, and a delivery when a call asks for it, as the dispatcher of EnTT | One message type is one queue. The barrier delivers the messages, and no call does: Minimal, Deterministic. | Two queues of one type must deliver at different times. |
| A send after a time, as `DelaySignalEntity` of Mass | A measure of time is no result. A module keeps in a component the round when a send is due, and sends in that round: Deterministic, Modular. | Many modules must delay sends in the same way, and each keeps the same code for it. |
| An emit that runs the observers inside the call, as `ecs_emit` of flecs or `trigger` of EnTT | Bridge delivers each message at the barrier, in a stated order. An emit in the call would run the code of other modules during a system: Deterministic. | A reader must act before the sender returns, and the next barrier is too late. |

## describe

`describe` gives the declaration and the layout of a type of the world, by its name or by its index.
A module uses it for a type whose schema header it does not compile: an editor, a loader of data, a save or a console.
It gets `at`: where a `bridge_lookup_t` is, in the scratch arena. It gives how many bytes the description has.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_lookup_t)`: *The size of a struct*. |
| `name` | Where the name of the type is, in the scratch arena. |
| `name_len` | How many bytes the name has: 1 to 127. With 0, `describe` finds the type by `index`, and reads no name. |
| `index` | The place of the type in the list of the world, from 0. |
| `out` | Where `describe` writes the description, in the scratch arena: a multiple of 8. |
| `out_len` | How many bytes the room at `out` has. |

The list of the world holds each type of the world, in the order of the bytes of their names.
A type that two modules declare is one item of the list. A reload takes the type that it replaces out of the list.
`bridge_text_t` is no declared type, thus it is not in the list.

The result is 0 if no type has that name or that index. A name with a zero byte is the name of no type.
Else the result is the size of the description. A result above `out_len` writes nothing.
A description of more than 4294967295 bytes gives that number, and no room holds it.

Then the module calls again, with that much room. Thus a call with an `out_len` of 0 asks only for the size.
To walk each type, a module calls with the index 0, 1 and on, until a result of 0.

### The description

At `out`, `describe` writes a `bridge_description_t`. The rows of the fields, the rows of the constants and the texts follow it.
Each offset of the description counts from the start of the private memory, and points into the room at `out`.
A text has no zero at its end.

| Field | Content |
| --- | --- |
| `declaration` | The declaration of the type, as its declarers state it, but `on_clone`: a `bridge_declared_t`, the first 44 bytes of a `bridge_declaration_t`. `struct_size` is the size of the whole description: *The size of a description*. `name` and `desc` point into the room. `on_unload` is 0, since each declarer states its own. |
| `fields` | Where the rows of the fields are: a `bridge_field_t` for each field of a struct, in the order of the descriptor. |
| `field_count` | How many fields the type has. 0 for an enum, a bitmask and a tag. |
| `constants` | Where the rows of the constants are, at a multiple of 8: a `bridge_constant_t` for each constant, in the order of the descriptor. |
| `constant_count` | How many constants the type has. 0 for a struct and a tag. |
| `on_clone` | Whether `clone` copies the type: an item of `enum bridge_on_clone`. It comes last, since a description is a format that lasts. |

A tag has a `desc_len` of 0, no field and no constant.
To declare the type, copy `declaration` into a `bridge_declaration_t`, and set its `on_clone` from the description.
Then set `on_unload`, set `struct_size` to `sizeof(bridge_declaration_t)`, and give its address to `declare` in `init` or `reload`.
A module needs a grant to declare a type of another namespace, as for each type: *Grants*.

#### The size of a description

A host keeps descriptions in its saves, and hands them back to `bridge_relay`. Thus the layout of a description is a format that lasts.
`struct_size` of its declaration states the size of the whole description, 64 bytes now.

- A later field of a description comes at its end, never inside it.
- `bridge_relay` reads a description of each size that a Bridge wrote, from 32 bytes up: through `desc_len`.
- A field that lies past `struct_size` is absent, and reads as 0: no `on_unload`, `storage` or `on_destroy`, no field rows and no constant rows.
- `on_clone` is absent below 64 bytes. A host reads it as `BRIDGE_ON_CLONE_COPY`, the behavior of the Bridge that wrote it. The refusal of 0 holds for `declare` alone.
- A size above the one that this Bridge knows is refused, with both sizes in the record.

`bridge_field_t` is a field of a struct:

| Field | Content |
| --- | --- |
| `name` | Where the name of the field is. |
| `name_len` | How many bytes the name has. |
| `offset` | Where the field is in the type, in bytes, as Bridge laid it out. |
| `count` | The length of an array, the room in the row of a list, or 0 for another field. |
| `kind` | What the field is: an item of `enum bridge_field_kind`. |
| `type` | For a field of a declared type, where the name of that type is, with its namespace. For a list, the name of the type of its items. Else 0. |
| `type_len` | How many bytes the name of that type has. Else 0. |

A field of a struct of another type is one row. `describe` of that type gives its fields.
An item of an array of `count` items is `count` times smaller than the field.

`bridge_constant_t` is a constant of an enum or a bitmask:

| Field | Content |
| --- | --- |
| `value` | The value of the constant. A bitmask keeps its bits in it. |
| `name` | Where the name of the constant is. |
| `name_len` | How many bytes the name has. |

`enum bridge_field_kind` has an item for each type of the type set, three for a declared type, and one for a list: `docs/extern/bridge_schema.h.md`, *The type set*.

| Item | The field is |
| --- | --- |
| `BRIDGE_FIELD_BOOL` | A `bool`. |
| `BRIDGE_FIELD_CHAR` | A `char`. |
| `BRIDGE_FIELD_INT8` | An `int8_t`. |
| `BRIDGE_FIELD_UINT8` | A `uint8_t`. |
| `BRIDGE_FIELD_INT16` | An `int16_t`. |
| `BRIDGE_FIELD_UINT16` | A `uint16_t`. |
| `BRIDGE_FIELD_INT32` | An `int32_t`. |
| `BRIDGE_FIELD_UINT32` | A `uint32_t`. |
| `BRIDGE_FIELD_INT64` | An `int64_t`. |
| `BRIDGE_FIELD_UINT64` | A `uint64_t`. |
| `BRIDGE_FIELD_FLOAT` | A `float`. |
| `BRIDGE_FIELD_DOUBLE` | A `double`. |
| `BRIDGE_FIELD_ENUM` | An enum that a module declared. `type` names it. |
| `BRIDGE_FIELD_BITMASK` | A bitmask that a module declared. `type` names it. |
| `BRIDGE_FIELD_TEXT` | A `bridge_text_t`: *Lists*. |
| `BRIDGE_FIELD_STRUCT` | A struct that a module declared. `type` names it. |
| `BRIDGE_FIELD_REF_KEEP` | A `bridge_ref_keep_t`: *References*. |
| `BRIDGE_FIELD_REF_CLEAR` | A `bridge_ref_clear_t`. |
| `BRIDGE_FIELD_REF_CASCADE` | A `bridge_ref_cascade_t`. |
| `BRIDGE_FIELD_LIST` | A list field: *Lists*. `type` names the type of its items, and `count` is its room in the row. |

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| An opaque type with its own code to write and read it, as `EcsOpaque` of flecs | Each field is a stated kind in the description, which the host, a save and the net read. An opaque type hides its layout from them: Explicit, Modular. | A value has a form that no field kind can state, for example a value of a library that hides its layout. |
| A compact encoding of a value, as `FMassInt16Real` of Mass | A field has a stated width, such as `BRIDGE_FIELD_INT16`, and the module states the scale: Minimal, Explicit. | Many modules must read one field with one scale, and each states the scale again. |

### The list in time

- The types change only in `bridge_load`, `bridge_unload` and `bridge_reload`. Thus each call of one phase sees the same list.
- An index can change at each load, unload and reload. A module keeps a name, and not an index.
- In a reload of a list, the new instances start in load order: `docs/extern/bridge.h.md`, *bridge_reload*. A module sees the new declaration of each type that a module before it declared.
- Thus a host loads a module that declares from `describe` after the declarers of those types. The order of the list of the reload does not matter.
- A module that declares a type from `describe` is a declarer. A change of the layout then needs it in the list of the reload.

A module sees every type, its own and those of the other modules. A declaration is no data, and the grants still guard each value.

`describe` gives no value. Each read and each write of a value stays with a slot, the grants and *Rules*.
`declare` stays in `init` and `reload`. For a type that a module meets after its `init`, the host reloads the module.
A cursor, a path such as `game:Body.at.z` or a reader of a file is a helper over the description. It belongs to a backend or to the project.

## find

`find` gives the module a slot for a type of the world that another module declared, by its name or by its index.
It gets `at`: where a `bridge_lookup_t` is, in the scratch arena, as for `describe`. It reads no description into `out`.
A generic module uses it for a type it has no header of: an editor, a loader of data, or a console.

The slot reads as a slot of `declare` does: in a term, in `attach` and `detach`, and in the cells of the span region.
The module writes the type only when its grants allow it: *Grants*. A type of another namespace needs a grant of `read` or `write`.
A type that the module already holds gives its slot again, so `find` and `declare` of one type give one slot.

The result is `BRIDGE_NO_SLOT` when no type has the name or the index, and for a type of another namespace that no grant names.
`BRIDGE_NO_SLOT` is `UINT32_MAX`, which no slot reaches.
A slot of `find` holds the type, as a slot of `declare` does. The type stays in the world while a module holds it.

A system of `BRIDGE_RUN_SPLIT` in more than one slice cannot call `find`, as for `alloc`.
When its last declarer unloads, its `on_unload` applies to its entities, and the type stays, empty, until each finder unloads.
A finder can attach the type after that. When no module holds the type and no field of another type names it, the type goes. Each entity then loses it, as with `BRIDGE_STRIP`.
A reload of a declarer that changes the layout of the type is refused while another module holds it: *At a reload*.

In `reload`, a module can find its own type and then declare it another way. It does that before it adds a system or an observer with the type, and before it queues a change of it. Else `declare` is refused: *At a reload*.

`find` runs at any time. In `init` and `reload`, it gives the slot of a new type at once.
In a phase, it gives `BRIDGE_NO_SLOT` for a type the module does not hold yet, and asks for that type.
In `shutdown`, it gives `BRIDGE_NO_SLOT` for such a type and asks for nothing, since no barrier comes for the module.

The next barrier turns each asked type into a slot, and lays the span region out for it. Each `find` after it gives that slot.
A slot never appears in a call: the span region keeps the layout of the last barrier, also after an apply.
A second ask of a type before the barrier asks for nothing more, so the type gets one slot.
`find` refuses the call if the `spans` of the module have no room for the cells of one type more: `docs/extern/bridge.h.md`, *The private memory*.
This holds in `init` and `reload` too, and not in `shutdown`.

An image holds which types each module found in a phase, and their slots. So after an apply, each `find` gives the same as in the world of the image.
A slot that the module found here and not there is gone: `find` gives `BRIDGE_NO_SLOT` for its type until the module asks again.

A module that keeps a slot of a phase keeps it in the world, for example in its persistent memory. Then the slot comes from the image with the types: *The state of a module*.
A system only reads by a slot of a phase. It cannot state the slot among its changes, so a write by it is refused: *add_system*.
In `shutdown`, and for a `bridge_write` of the host as the module, only the grants of the module decide.

## queued

`queued` copies the changes that the module queued since the last barrier: each `attach`, `detach`, `destroy`, `clone`, `resize` and `send`, in order.
A module reads what it will change before a barrier applies it, for example to skip a second spawn of one thing.
An exclusive system reads 0, since each of its changes applied at its call.
It gets `out`, where the room for the copy begins, and `len`, the bytes of the room. `out` is a multiple of 8, and the room lies in the scratch arena.

The result is how many bytes the changes take. Each change takes `BRIDGE_CHANGE_BYTES` of the size of its value: *bridge_header_t*.
A result above `len` writes nothing. Then the module calls again with that much room, as for `describe`.
So a call with a `len` of 0 asks only for the size, and a result of 0 tells that nothing waits.

Each change begins with a `bridge_change_t`, and the value of an `attach` or a `send` follows it, zero-filled up to a multiple of 8.
After a `clone` come 16 bytes for each source: its id, then the new id.
After a `resize` come 8 bytes: `field`, then `room`.
The value of an attach is followed by the items of each list whose `at` is not 0, each list at a multiple of 8.
There, `at` tells where the items of the list begin, counted from the start of the value.

| Field | Content |
| --- | --- |
| `id` | The entity, or 0 for a singleton and a `send`. |
| `slot` | The slot of the component or the message, or `BRIDGE_NO_SLOT` for a `destroy` and a `clone`. |
| `kind` | `BRIDGE_CHANGE_DESTROY`, `BRIDGE_CHANGE_ATTACH`, `BRIDGE_CHANGE_DETACH`, `BRIDGE_CHANGE_CLONE`, `BRIDGE_CHANGE_RESIZE` or `BRIDGE_CHANGE_SEND`: an item of `enum bridge_change_kind`. |
| `size` | How many bytes the value has, with the items of its lists. 0 for a `detach` and a `destroy`, 16 for each source of a `clone`, and 8 for a `resize`. |
| `pad` | 0. |

The queue holds only the changes of the module, from each of its systems and observers that ran since the barrier.
A spawn queues no change: an `attach` to the new id does.

## References

A field can hold the id of another entity: a parent, an owner, a target.
Its type in the descriptor tells what happens to it when that entity goes.

| Type | When the named entity goes |
| --- | --- |
| `bridge_ref_keep_t` | The id stays. Its old generation names nothing. |
| `bridge_ref_clear_t` | The field becomes 0 at that barrier. |
| `bridge_ref_cascade_t` | The holder goes too, at that barrier, and so do its own holders, in turn. |

Each is a `uint64_t`. A type holds references when one of its fields clears or cascades, at any depth of its structs and arrays.
Bridge keeps an index of those fields, sized by `[budget] references`: `docs/extern/bridge.h.md`, *References*.
A singleton may clear, and may not cascade: no destroy reaches it.

A field that names its own entity goes with that entity. That reference clears no field and destroys no other entity, as the holder is already gone. Holders that name the entity still go or clear by their own references: Explicit.

Bridge sees a new id only through an attach. So `add_system` and `observe` refuse a term that writes a type that holds references.
The `write` cell of such a type is 0.

An attach whose id is already dead clears its field at the barrier, or destroys its holder before the barrier ends.
An id that `spawn` has not handed out yet is no entity yet, and it is not dead. The field keeps it, and the holder stays.
A cascade asks no grant, as its declarer chose it. A component of `BRIDGE_ON_DESTROY_KEEP` turns the holder into a husk: *A husk*.
A holder that keeps a component needs room for its husk: without it, the holder stays, and goes at the first barrier that has room.

A holder that gets a live name or loses the component before that barrier does not go. The same is true if a spawn gives the id that it names.

An id that is no entity yet goes when the block that holds it goes. Then the field becomes 0, or the holder goes, as for an entity that goes:

- An unload gives back all ids of the module.
- A reload that is taken gives back the ids of the old workers, and those over the new `spawns`.
- A reload that fails once the old instance is shut down gives back the ids of the new workers. The old ones stay held.

No observer hears a clear. With `track_changes`, the column counts as changed.

A husk stays when what it names goes. Its field of `bridge_ref_cascade_t` then keeps the id, which names nothing.

The policy is stated for each field, as Bevy and flecs state it for each relation. So one component can hold two references of two policies.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| One policy for each type, in its declaration | A component with two references of two policies would need two components: Explicit. | No component holds more than one reference. |
| Pairs and wildcards, as `ecs_pair` of flecs | A table for each target, and a larger query engine: Scalable, Minimal. | A query must find its target in the archetype, and the list of a target term is too slow. |
| A refusal of a destroy while a holder names its target, as `Panic` of flecs | A destroy that one module queues would stop the module of a holder: Modular. | A project needs a destroy refused while a holder names its target. |
| A removal of the component when its target goes, as `Remove` of flecs and a relation of Bevy | The component can hold more fields than the reference, and a removal would drop them. A clear writes 0, which a reader tests: Explicit. | A component that holds only its reference must leave its holder, so that a query skips it. |
| A query of the holders, as Bevy keeps them on the target | *holders* gives them for one target, and no term matches on them. A term would need the holders in the archetype, as pairs do: Minimal. | A system must walk the holders of many targets in each phase. |
| An element that a relation adds to each entity in it, as Mass adds | A reference adds nothing to its target, so a reference moves no row to another table: Fast. | A target must find its holders in its walk, and *holders* costs too much. |
| A policy for each role of a relation, as `DestructionPolicy` of Mass | The type of each field states keep, clear or cascade, where the reference is: Explicit. | One field must act in two ways, by the role of the entity that it names. |
| A patch of the holder by code outside the relation, as `Splice` of Mass | A field of `bridge_ref_clear_t` becomes 0, and with `track_changes` its column counts as changed. A system with a term of `BRIDGE_CHANGED` finds it, and patches the holder with an attach: Minimal, Extensible. | Many modules must patch their holders in the same way, and each keeps the same code for it. |
| A destroy that calls code of the user, as `Custom` of Mass | A field of `bridge_ref_keep_t` keeps the id. An observer of `BRIDGE_ON_LEAVE` hears the target go, and a read of the id finds it dead by its generation: Minimal, Extensible. | A module cannot find the holders of a field that keeps, and *holders* must list them. |

## holders

`holders` lists the entities that name a target in a field of clear or cascade of one component.
Its `at` is the place of a `bridge_holders_t` in the scratch arena, and its result is the count of holders.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_holders_t)`: *The size of a struct*. |
| `slot` | The component, as a slot from `declare` or `find`. |
| `target` | The id that the holders name. |
| `out` | Where to write the ids: inside the scratch arena, at an offset that is a multiple of 8. |
| `out_len` | How many bytes `out` has. |

When the count does not fit `out_len`, nothing is written, and the module asks again with a larger room, as for `describe`.
The ids follow the order in which the index got them, which repeats on each run.
The index changes only at a barrier, so a phase sees one list.
A stale id has no holder. The entity of the singletons is the id 0.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| One holder for each target, as the one-to-one relations of Bevy or `bExclusive` of Mass | A field holds one id, and an entity carries one value of a component, so a holder names one target. *holders* gives the holders of a target, and a module that finds two detaches one: Minimal, Extensible. | Two modules that do not know each other must keep one relation of one holder. |

## clone

`clone` makes a new entity for each id of a list, with a copy of each component of that id.
Its `at` is the place of a `bridge_clone_t` in the scratch arena, and its result is `count`.

| Field | Content |
| --- | --- |
| `struct_size` | `sizeof(bridge_clone_t)`: *The size of a struct*. |
| `count` | How many sources the list has: 1 at least. |
| `from` | Where the source ids are: inside the scratch arena, at an offset that is a multiple of 8. |
| `out` | Where to write the new ids, `count` of them, with the same bounds. The 2 lists can share bytes: Bridge reads each source before it writes the first new id. |

The new ids come at once, from the block of `spawn`, in the order of the list.
The barrier gives each copy the components that its source carried before that barrier, with the values of the end of the phase.
A toggle keeps its bit. A sparse set and a direct-indexed component are copied as well.

The copied references are remapped: a field of any kind that held a source of the list now holds the copy of that source.
A reference out of the list keeps its id. When a source comes twice in the list, a reference to it names its first copy.
Thus a group, such as a body and its wheels, comes out as a new group in one call.

No other call remaps. A host remaps a save itself, from the kind and the offset of each reference field that `bridge_describe` gives.
`clone` copies inside one world. A copy into another world is a save and a load of the Bridge-Host part `save` with `SAVE_NEW_IDS`, which remaps each reference.

These are not copied:

- a component of `BRIDGE_ON_DESTROY_KEEP`, since one entity owns what it holds: an observer of the module gives the copy its own, as Unity does;
- a component of `BRIDGE_ON_CLONE_SKIP`, since its declarer said so;
- a singleton, which is on no entity;
- a source that is dead, a husk, or made in the same phase: its copy has no component, and its id stays good.

A later `attach` or `detach` of a new id, before the barrier, changes the copy that this barrier makes.
A `destroy` of a new id before that barrier leaves no copy of its source.

A prefab is a tag of `BRIDGE_ON_CLONE_SKIP`, which each query of copies states `BRIDGE_NOT` of. No copy carries it.
An observer hears each copy as an entity that enters, with each component attached. With `track_changes`, each copied column counts as changed.
Each component that a source carries needs a grant to write it, or the namespace of the module: *Grants*.

When the barrier finds no table or column for a copy, the copy stays empty, as for an attach: `docs/extern/bridge.h.md`, *Running out*.

`clone` copies values. No entity reads a value through its template, so a read costs no more after a clone.
The module states each source in the list. Bridge follows no reference field to find more sources, and keeps no group on a root.
`clone` makes new entities only. To fill an entity that exists from a template, attach each value.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Inheritance, as `IsA` of flecs | A read through the template costs time at each read. | Many entities share one value that changes, and the copies cost more than the reads. |
| A copy that follows the reference fields | It would copy entities that the call does not name. *holders* lists the entities that refer to one entity. | *holders* cannot list a group, such as a group of many levels. |
| A group kept on the root, as `LinkedEntityGroup` of Unity | The module states the list at each call, so no buffer hides a member: Explicit. | A host must clone a group that no module lists. |
| A copy into an entity that exists, as `ecs_clone` of flecs with a `dst`, and `clone_entity` of Bevy | It would mix two sets of components, and an attach of each value does it already: Minimal. | A module must refill many live entities from one template in each phase. |
| A copy of the types alone, as `copy_value` false of flecs | A value of zeros is no stated value. An attach of `BRIDGE_ZEROED` gives it where a module wants it: Explicit. | The copy of the values costs more than the writes that follow it. |
| A copy by a loop over each pool, as EnTT gives it with `registry.storage()` | A group would take a call for each member, and the remap would be the work of the module: Minimal. | No template holds more than one entity. |
| A copy of the name, which `ecs_clone` leaves out | Bridge has no names of entities. | Bridge names entities. |
| The slots of the children, as flecs gives | A clone gives the new ids in the order of the sources. So a module maps a slot by its place: Minimal, Deterministic. | A module must find a copy by a name, and its place in the list cannot give it. |
| A clone function for each type, as Bevy gives | `clone` copies the values, and an observer of the module that hears the copy enter fixes it. Bridge calls no code of a type: Minimal, Modular. | A copy must be fixed before any observer runs. |
| A move of the components to a new entity, as `move_components` of Bevy | A clone, then a detach in the source, gives it: Minimal. | A profile shows the copy of a large component as a cost that matters. |
| A scene with patches of fields, as the scenes of Bevy | An attach of a whole value after the clone gives it, before the barrier: Minimal. | A scene must change some fields of many copies, and the attach of whole values after the clone costs too much. |
| A template that the data builds from settings with traits, as the templates of Mass | The data of the game builds the template in a module or in the host. The clone of the template entity then makes each spawn: Modular, Minimal. | Many modules must build entities from one form of data, and each keeps the same code for it. |

## When a type changes

At a reload, the new instance can declare a type with another layout or with another storage layout.
If another loaded module declares the type, the reload fails, and the record names the other modules.
To change such a type, reload every module that declares it as one list, or unload the others first.
A declarer left out of the list blocks the change, and the record names it.
If this module alone declares the type, or no module does, Bridge moves its rows to the new layout: all of them, or none.
Bridge matches the fields by their names, and by the old names that the descriptor states: `docs/extern/bridge_schema.h.md`, *Renamed fields*.

| Change | Result |
| --- | --- |
| A field added | Its bytes are zero. `reload` can give it a value. |
| Fields in another order | Each field goes to its new offset. |
| An array made longer | It keeps its values, and the rest is zero. |
| A field removed | A loss: its values go. |
| A toggle with another layout | A row that is off stays off. |
| An array made shorter | A loss: its end goes. |
| A list or a string gone, also with the struct or the end of an array that holds it | The reload fails: *Lists*. |
| A field renamed, its descriptor stating the old name | It keeps its values. |
| A field renamed, no old name stated | A field removed, which is a loss, and a field added. |
| A field of another type | The reload fails. |
| A struct that a field names, changed | The same rules, one level down. |
| A constant of an enum or a bitmask gone, or with another value | The reload fails. A constant added is nothing. |
| An enum or a bitmask of another integer | The reload fails. |
| A type of another kind | The reload fails. |
| A type that a component of another module has a field of, at any depth | The reload fails. |
| A type that a component has a field of, when no new instance declares that component | The reload fails, unless no module holds the component any more. |

Bridge also lays out again a component with a field of a type that changed, when a new instance declares the component.

A type stays after its last declarer goes, while another type has a field of it, or a module that found it holds it.
If a field below such a type changes, a new instance must declare the type again, with the type of its field declared first. Else the reload fails, and the record names the type.
The reason is that a description names the type of a field by its name, and that name gives the new layout. So a tool would read each value of a type that kept the old one wrong.
A type that only the old instance found goes with it, and needs no declaration.

The bytes that the compiler leaves between two fields are no value. A move to a new layout keeps them or clears them.
A loss needs its name in `losses` of the config: `docs/extern/bridge.h.md`, *The losses*.
Else the reload fails, and the record names each loss and how many rows hold it.

A reload can also move a component to another storage layout:

| From, to | Result |
| --- | --- |
| A table, a sparse set, direct-indexed or a toggle, to one of the others | Each entity keeps its value. In a toggle, each row is on. |
| Any, to a singleton | With no entity, the singleton has no value. With one, it has its value. With more, the reload fails. |
| A singleton, to any other | The reload fails: no entity can carry the value. |
| Any, to a message | With no entity, the type becomes a message. With one or more, the reload fails, since no entity carries a message. |
| A message, to any other | No entity carries the component, and a singleton has no value. The messages of the type go. |
| A toggle, to any other | Bridge carries a row that is off as the others. That is a loss, named by the component alone. |

A reload that states another `on_destroy` for a type fails, also for the one declarer: *bridge_on_destroy*.
So does one that states another `on_clone`: *bridge_on_clone*.

No observer hears a move, since no entity gains or loses a component.
While the rows move, the type counts two times against `types`, and needs room in two places. Without the room, the reload fails.
To make a message of a component that entities carry, detach it from each entity first, or declare the message under a new name.
For a change that no rule covers, declare a component of a new name, and copy the values with a system.
Then do not declare the old component any more.

## Rules

A module keeps these five rules on each backend.
Bridge does not enforce them: a module that breaks one gets wrong values, and no record.

- Do not write a component through a term of `BRIDGE_READ`.
- Do not keep a reference into storage across a barrier: a row, a span or an address in a column.
- Do not keep an offset into the scratch arena across a phase, also the text of a log line.
- Do not rely on the order of the rows and the spans: it changes when entities come and go.
- Do not rely on which of two systems runs first, if nothing orders them.

## Messages

An entry that refuses a call writes one of these reasons. The record of the host gives it: `docs/extern/bridge.h.md`, *Messages*.
In `init`, the reason follows `did not load:`. In `reload`, it follows `was not reloaded:`. In a system, it follows `failed:`.

Angle brackets mark a part that changes: `docs/extern/bridge.h.md`, *Messages*.
For an observer, a reason says `observer` and `an observer` in place of `system` and `a system`.
Only a system names a phase, so a reason about a phase has no form for an observer.

### A declaration

`declare` writes one of these reasons when it refuses a type:

- `declare: what it states lies outside the scratch arena`
- `declare: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `declare is called outside init`
- `declare: its name has <count> bytes, and a name has 1 to 127`
- `declare: its name has a zero byte`
- `declare: a name or a descriptor lies outside the scratch arena`
- `type '<type>' has no namespace`
- `type '<type>': its kind is unset`
- `type '<type>': its kind is <value>, which is no value of enum bridge_kind`
- `type '<type>' is a tag, and a tag has no bytes and no descriptor`
- `it may not declare '<type>': that is another namespace's, and no grant names it`
- `type '<type>': on_unload is unset`
- `type '<type>': on_unload is <value>, which is no value of enum bridge_on_unload`
- `type '<type>': its storage layout is unset`
- `type '<type>': its storage layout is <value>, which is no value of enum bridge_storage`
- `type '<type>': on_destroy is unset`
- `type '<type>': on_destroy is <value>, which is no value of enum bridge_on_destroy`
- `type '<type>': on_clone is unset`
- `type '<type>': on_clone is <value>, which is no value of enum bridge_on_clone`
- `type '<type>' is a singleton, and a singleton states BRIDGE_ON_DESTROY_REMOVE`
- `type '<type>' is one more than [budget] types of <count>`
- `type '<type>' is one more than [budget] sparse_sets of <count>`
- `type '<type>' is one more than [budget] direct_indexed of <count>`
- `type '<type>' is a singleton, and [budget] columns of <bytes> bytes has no room for its <bytes> bytes`
- `type '<type>' is direct-indexed, and [budget] columns of <bytes> bytes has no room for a cell of <bytes> bytes for each of <count> entities`
- `type '<type>' holds <count> lists or strings, and [budget] columns of <bytes> bytes has no room for their cells`

When a singleton or a direct-indexed type holds lists, its reason ends with `, and the cells of its lists`.
- `type '<type>' has another component layout here: fingerprint <fingerprint>, and it was declared with <fingerprint>`
- `type '<type>' is stated as <layout> here, and it was declared as <layout>`
- `type '<type>' is a message, and [budget] messages is none`
- `type '<type>' is a message, and holds a list, a string or a reference that clears or cascades`
- `type '<type>' states on_destroy <item> here, and it was declared with <item>`
- `type '<type>' states on_clone <item> here, and it was declared with <item>`
- `out of memory: there was none for type '<type>'`
- `out of memory: there was none for the descriptor of '<type>'`
- `type '<type>' holds a reference that clears or cascades, and [budget] references is none`
- `type '<type>' is a singleton, which is never destroyed, so it holds no reference that cascades`
- `out of memory: there was none for the references of type '<type>'`
- `type '<type>' holds a list or a string, and [budget] heap is none`
- `type '<type>' holds a list whose items hold a string, a list or a reference`
- `out of memory: there was none for the lists of type '<type>'`

`declare is called outside init` also tells a call outside `reload`.
`<item>` is the name of an item of `enum bridge_on_destroy` or `enum bridge_on_clone`, for example `BRIDGE_ON_DESTROY_KEEP`.
When other modules declare or find the type, the reason of a layout or of a storage layout ends with `. It is also used by '<module>'`, and the other modules.
`docs/extern/bridge_schema.h.md`, *Messages* gives the reasons of a descriptor.

### A description

`describe` writes one of these reasons when it refuses a call:

- `describe: what it states lies outside the scratch arena`
- `describe: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `describe: its name has <count> bytes, and a name has 1 to 127`
- `describe: its name lies outside the scratch arena`
- `describe: its room lies outside the scratch arena`
- `describe: its room is not at a multiple of 8`

`find` writes the first four reasons of `describe` with `find:` in place of `describe:`.

`declare`, `find`, `add_system` and `observe` write this reason when the module has no room for one slot more:

- `its spans of <bytes> bytes do not hold a column_base of <count> types by <count> tables, which with its queries is <bytes> bytes at this call, and a later one can need more: load it once with large spans, and read spans_peak`

`queued` writes one of these reasons when it refuses a call:

- `queued: its room lies outside the scratch arena`
- `queued: its room is not at a multiple of 8`

### At a reload

`declare` writes one of these reasons at a reload, when a type cannot change as the new instance states it:

- `type '<type>' is declared another way than '<system>' found it`
- `type '<type>' is declared another way than a change of it that is queued`
- `type '<type>' has another component layout here, and '<component>', which module '<module>' uses, has a field of it`
- `type '<type>' is <kind> here and was <kind>: a reload does not change what kind of type one is`
- `type '<type>' is an integer of <bytes> bytes here and was one of <bytes>: every value kept of it would be read as another`
- `type '<type>' is of the integer <integer> here and was of <integer>: every value kept of it would be read as another`
- `type '<type>' has no constant '<name>' here, which it had: a value kept of it would mean nothing`
- `type '<type>': its constant '<name>' is <number> here and was <number>, and every value kept of it would mean something else`
- `field '<path>' is of another type than it was, and bytes of one type are not a value of another`
- `type '<type>' has another component layout here, and <count> rows would lose <names>. A reload that accepts that states each among its losses`
- `type '<type>' is a singleton, and is not moved to <layout>: there is no entity to carry it`
- `type '<type>' is carried by <count> entities, and is not moved to a singleton: nothing says which of them has its value`
- `type '<type>' is carried by <count> entities, and is not moved to a message: no entity carries a message`
- `type '<type>' is a toggle that is off for <count> rows, and as <layout> they are carried like the rest. That is a loss this reload does not accept: '<type>'`
- `out of memory: there was none to work out how '<type>' is laid out again`
- `field '<path>' is a list or a string, and a reload keeps each one that a type had`
- `field '<path>' holds a list or a string, and a reload keeps each one that a type had`
- `field '<path>' is a list whose items or room are not as they were, and a reload keeps the items of a list as they are`

### add_system and observe

`add_system` and `observe` write one of these reasons when they refuse a system or an observer:

- `add_system: what it states lies outside the scratch arena`
- `add_system: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `add_system is called outside init`
- `add_system: a phase lies outside the scratch arena`
- `a system names phase '<phase>', which the deployment did not declare`
- `a system names phase '<phase>' as it is, and its config also maps '<name>' to that phase`
- `observe: what it states lies outside the scratch arena`
- `observe: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `observe is called outside init`
- `observe: its events are unset, or name one there is not`
- `observe: BRIDGE_ON_MESSAGE is heard alone, with one term`
- `it registers one more than [budget] systems of <count>`
- `a system asks for <count> terms, which is more than [budget] terms of <count>`
- `system: its name has <count> bytes, and a name has 1 to 127`
- `system: its name has a zero byte`
- `system: a name, a term or a change lies outside the scratch arena`
- `a system states <count> changes, and the module declared <count> types`
- `system '<name>' states idle <value>, which is neither BRIDGE_IDLE_RUN nor BRIDGE_IDLE_SKIP`
- `system '<name>' skips when idle, and no term of BRIDGE_AND, BRIDGE_CHANGED or BRIDGE_OR selects a row for it`
- `system '<name>' states run <value>, which is not BRIDGE_RUN_SHARED, BRIDGE_RUN_EXCLUSIVE, BRIDGE_RUN_SPLIT or BRIDGE_RUN_PINNED`
- `'<name>' is a reserved name, and no system may take it`
- `'<name>' has '<character>' in it, and no system may have '@' or ':' in its name`
- `'<name>' is registered twice`
- `observer '<name>' has no term, and so nothing to observe`
- `change <index> of system '<name>' names slot <slot>, which it never declared`
- `system '<name>' may not attach or detach '<component>': no grant says so`
- `system: before lies outside the scratch arena`
- `a system states <count> systems before it, and the module registered <count>`
- `before <index> of system '<name>' names slot <slot>, which is not an earlier system`
- `before <index> of system '<name>' names system '<name>', which is of another phase`
- `out of memory: there was none for system '<name>'`
- `out of memory: there was none for the removed values of observer '<name>'`

### A term

`add_system` and `observe` write one of these reasons when they refuse a term:

- `term <index> of system '<name>' names slot <slot>, which it never declared`
- `term <index> of system '<name>': its access is unset`
- `term <index> of system '<name>': its access is <number>, and there is read and write`
- `term <index> of system '<name>': its operator is unset`
- `term <index> of system '<name>': its operator is <number>, and there are seven`
- `term <index> of system '<name>': its field is <number>, and only a target term follows a field`
- `term <index> of observer '<name>': an observer hears the components of its own entity, so it has no target term`
- `term <index> of system '<name>': a target term follows the closest earlier term that is not one, and there is none`
- `term <index> of system '<name>': it follows term <index>, which is not of BRIDGE_AND`
- `term <index> of system '<name>': it follows reference <number> of '<component>', which holds <count> that clear or cascade`
- `system '<name>': a change of a target is no change of the walked table, so a system with a target term has no term of BRIDGE_CHANGED`
- `term <index> of system '<name>': '<component>' is kept in no table, and a group of BRIDGE_OR selects tables`
- `term <index> of system '<name>' is a group of BRIDGE_OR alone, which BRIDGE_AND states`
- `term <index> of observer '<name>': an observer hears no write in place, so it has no term of BRIDGE_CHANGED`
- `term <index> of system '<name>': BRIDGE_CHANGED needs track_changes of the deployment`
- `system '<name>' may not write '<component>': no grant says so`
- `term <index> of system '<name>': '<component>' holds a reference that clears or cascades, which only an attach changes`
- `term <index> of system '<name>': '<component>' is kept in a sparse set, and only the term that leads the walk is of BRIDGE_CHANGED`
- `term <index> of system '<name>': '<component>' is a singleton, and is on no entity a system walks. It is stated optional and read where it is`
- `term <index> of system '<name>': '<component>' is direct-indexed, and does not select what a system walks. It is stated optional and reached by the entity's id`
- `term <index> of system '<name>': '<component>' is a message, which only an observer of BRIDGE_ON_MESSAGE reads`
- `term <index> of observer '<name>': an observer of BRIDGE_ON_MESSAGE hears a message, and '<component>' is none`
- `term <index> of observer '<name>': an observer of BRIDGE_ON_MESSAGE reads its message, with BRIDGE_AND and BRIDGE_READ`

### A change

`spawn`, `attach`, `detach`, `destroy` and `alloc` write one of these reasons when they refuse a call:

- `spawn: it stated that it spawns nothing`
- `spawn: its spawns of <count> between two barriers are used up`
- `spawn: [budget] entities of <count> is reached`
- `attach names slot <slot>, which it never declared`
- `it may not attach '<component>': no grant says so`
- `system '<name>' may not attach '<component>': it is not among the changes it stated`
- `attach: '<component>' is a tag, and is handed a value`
- `attach: the value lies outside the scratch arena`
- `attach: '<component>' is a singleton, and its id is 0`
- `attach: the id 0 is no entity, and '<component>' is not a singleton`
- `attach: the list at byte <bytes> of '<component>' counts <count> items, and its room in the row holds <count>`
- `attach: the items of the list at byte <bytes> of '<component>' lie outside the scratch arena`
- `attach: '<component>' is a message, which no entity carries`
- `destroy: the id 0 is no entity`
- `it stated that it queues no change`
- `its changes of <bytes> bytes are used up`
- `out of memory: there was none for the mark of its queue`
- `alloc: it stated that it keeps nothing in the persistent arena`
- `alloc: its persistent of <bytes> bytes is exhausted`
- `<entry>: '<name>' splits, and the slices of a system run at once, so the order of the call would not be fixed`

For `detach`, a reason says `detach` in place of `attach`.

`clone` writes one of these reasons when it refuses a call:

- `clone: what it states lies outside the scratch arena`
- `clone: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `clone: its count is 0, and it clones one entity at least`
- `clone: its sources are not at a multiple of 8`
- `clone: its sources lie outside the scratch arena`
- `clone: its new ids are not at a multiple of 8`
- `clone: its new ids lie outside the scratch arena`
- `clone: source <index> is the id 0, which is no entity`
- `clone: it copies '<component>', which it may not write: no grant says so`
- `clone: it stated that it spawns nothing`
- `clone: [budget] entities of <count> is reached`
- `clone: its spawns of <count> between two barriers are short of <count> new ids`

`resize` writes the reasons of `attach` about its slot, its grant and its id, with `resize` in place of `attach`. It also writes one of these:

- `resize: what it states lies outside the scratch arena`
- `resize: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `resize: '<component>' has no list at byte <bytes>`
- `resize: a room of <count> items, for the list at byte <bytes> of '<component>', is more than [budget] heap of <bytes> bytes`

`send` writes the reasons of `attach` about its slot and its grant, with `send` in place of `attach`. It also writes these:

- `send: '<component>' is no message`
- `send: '<component>' is a tag, and is handed a value`
- `send: the value lies outside the scratch arena`

`holders` writes one of these reasons when it refuses a call:

- `holders: what it states lies outside the scratch arena`
- `holders: its statement has <bytes> bytes, and this Bridge reads <bytes>`
- `holders: [budget] references is none`
- `holders: it names slot <slot>, which it never declared`
- `holders: its room is not at a multiple of 8`
- `holders: its room lies outside the scratch arena`

### A barrier

A barrier writes this record when it refuses a destroy:

- `module '<module>' asked to destroy entities that carry nothing it may write. Left as they were: <count>`

The count includes each id that no `spawn` handed out yet.

A barrier writes this record when it refuses an attach or a detach of an id that no `spawn` handed out yet:

- `module '<module>' asked to attach or detach a component of an id that spawn never handed it. Left undone: <count>`

A barrier writes this record, of the level `BRIDGE_WARN`, for each module with edits that changed nothing, other than the module of a `bridge_write`:

- `module '<module>' changes nothing with <count> of its edits: their entity is dead, or a husk that they cannot change`

When the module stops while its gap holds such records back, one more record comes.
The sum that the gap held back ends it: `docs/extern/bridge.h.md`, *Failures*. Its text gives no count:

- `module '<module>' changes nothing with its edits: their entity is dead, or a husk that they cannot change`

### The log line

The host gets this text in place of the text of a line whose text is not in the scratch arena:

- `(a log line whose text lies outside the scratch arena)`
