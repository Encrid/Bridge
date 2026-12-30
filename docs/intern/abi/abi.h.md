# src/abi/abi.h

This header gives the ABI: the fourteen entries that a module imports.
It also gives what the rest of the library asks of the files of the ABI.

## The entries

A module calls three entries to register, in its first call: `init`, or `reload` at a reload.

```text
declare(at)       -> slot
add_system(at)    -> slot
observe(at)       -> slot
```

Each of the three takes the offset of one struct in the scratch arena of the module.
The structs are `bridge_declaration_t`, `bridge_system_statement_t` and `bridge_observer_statement_t`.
A name is allowed in them, because a registration is not on the hot path.

A module calls the other eleven entries at any time:

```text
spawn()                  -> id
destroy(id)
attach(id, slot, ptr)
detach(id, slot)
alloc(len)               -> offset into the persistent arena
describe(at)             -> size of the description
find(at)                 -> slot, or BRIDGE_NO_SLOT
queued(out, len)         -> size of the queued changes
holders(at)              -> count of the holders
clone(at)                -> count of the new ids
resize(at)
send(slot, ptr)
```

Every pointer argument is an offset that lies in the scratch arena of the caller: `docs/intern/abi/abi_entry.h.md`, *The scratch arena*.
An entry reads what it is handed during the call, and the scratch that held it is free after the call.

`destroy`, `attach`, `detach`, `clone`, `resize` and `send` queue a change for the next barrier: `docs/intern/abi/abi_calls.c.md`.
An exclusive system applies each one before it returns: `docs/intern/abi/abi_now.c.md`.
So a row exists at the next barrier, and not before.
`attach` carries the first value of the component: Bridge copies the value at the call, so the scratch arena can be reset before the barrier.
`spawn` gives a usable id at once: `docs/intern/abi/abi_calls.c.md`, *spawn*.
So a system can spawn a parent and give its id to the children in the same call.

A shared system has no immediate form of these entries.
A span is a snapshot of the last barrier, so a row made at once would not be reachable.
And the last row of a table fills the place of a row that leaves, while other systems walk it.
An exclusive system runs alone, so an apply writes its views again before the entry returns.
It then reads its spans and cells again, since the rows moved: `docs/extern/bridge_abi.h.md`, *An apply*.

No entry lets a module call another module: `docs/extern/bridge_abi.h.md`, *The exports*.
A module writes data in place of a call, and a system or an observer that subscribes to the data does the work.
To read and to write a component is not an entry either: a system reads its spans and writes its columns.
There is no entry for each frame: all the work of a frame is in systems, and each system has a phase.

Each entry is a `backend_fn_t`: it takes the module as `ud`, its arguments as 64-bit values in `a`, and writes its results in `r`.
`docs/intern/abi/abi_define.c.md`, *The signatures*, gives the signature of each entry.

## What a pass depends on

A pass depends on storage, on the phase that the host asks for, and on what the native modules wrote.
Nothing else comes in: a value from outside reaches the other modules as a column that a native module writes, applied at a barrier.
Three facts make it so:

- No module can call another, so no value comes back as a result of a call.
- The code of a native module runs inside a phase.
- Two writers of one component never run at the same time, so the order of the others cannot change the result.

So the entries of a phase do not touch storage, and what a module asks for is the same whoever ran beside it.
An id comes from a block set aside for the module, arena space from its own share, and a change goes on its own queue.
The barrier applies the queues in an order that never changes.
So these are the same on each run: the ids that a module gets, its offsets in the arena, and the rows of its changes.

A timeout is the one thing that is not the same on each run.
The same `init` can end on a quiet machine and be stopped on a busy one.

No entry takes a lock.
Bridge runs one system of a module at a time: `docs/extern/bridge.h.md`, *bridge_run_phase*.
So the block of ids, the share and the queue of a module each have one writer.

## A refused entry

An entry that cannot do what it is asked writes why in the record of the module, and gives non-zero.
The non-zero result stops the invocation that made the call: `docs/intern/abi/abi_define.c.md`, *The signatures*, tells how a backend does it.
The invocation is then a failed system, or a failed first call: `docs/intern/module/module.h.md`, *When a call fails*.

The first refusal of a call is the reason, and Bridge keeps it.
A backend that cannot unwind a module lets the module run on, and what the module meets after the refusal is a consequence of it.
The reason becomes the failure of the invocation: `src/module/module_call.c` reads it for a lifecycle call, and `src/schedule/schedule_dispatch.c` for a system.

`spawn` gives an id and no status, so a module has nothing to test: the failure cannot be a value.
The same holds for each refusal, for example a `spawn` past `spawns`, or an `attach` of a slot never declared.
A module that spawns too much costs itself one invocation, and costs the other modules nothing.
A `declare` or an `add_system` past `[budget] types`, `systems` or `terms` fails the first call of the module.

## Types

| Type | Content |
| --- | --- |
| `abi_entry_t` | One import of the ABI: its `name`, `fn`, which is the function that does the entry, and its signature. |

The signature of an `abi_entry_t` is `params` and `param_count`, and `results` and `result_count`: at most 3 parameters and 1 result.

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `abi_check_name` | `src/abi/abi_stated.c` | Refuses a name of a wrong length: `docs/intern/abi/abi_stated.c.md`, *Functions*. |
| `abi_refuse` | `src/abi/abi_alloc.c` | Refuses the call in progress: `docs/intern/abi/abi_alloc.c.md`, *Functions*. |
| `abi_define` | `src/abi/abi_define.c` | Defines the imports of an instance: `docs/intern/abi/abi_define.c.md`, *Functions*. |
| `abi_marks` | `src/abi/abi_alloc.c` | Makes room for the marks: `docs/intern/abi/abi_alloc.c.md`, *Functions*. |
| `abi_take_range` | `src/abi/abi_range.c` | Goes to the next range of a share: `docs/intern/abi/abi_range.c.md`, *Functions*. |
| `abi_read_value` | `src/abi/abi_value.c` | Finds the value of an attach: `docs/intern/abi/abi_value.c.md`, *Functions*. |
| `abi_park` | `src/abi/abi_alloc.c` | Parks a system for a reload: `docs/intern/abi/abi_alloc.c.md`, *Functions*. |
| `abi_unpark` | `src/abi/abi_alloc.c` | Puts a parked system back: `docs/intern/abi/abi_alloc.c.md`, *Functions*. |
| `abi_hear` | `src/abi/abi_system.c` | Lists a change for an observer: `docs/intern/abi/abi_system.c.md`, *Functions*. |
| `abi_keep_removed` | `src/abi/abi_removed.c` | Keeps the removed values of a trigger: `docs/intern/abi/abi_removed.c.md`, *Functions*. |
| `abi_declare` | `src/abi/abi_declare.c` | `declare(at) -> slot`: `docs/intern/abi/abi_declare.c.md`, *Functions*. |
| `abi_add_system` | `src/abi/abi_system.c` | `add_system(at) -> slot`: `docs/intern/abi/abi_system.c.md`, *Functions*. |
| `abi_observe` | `src/abi/abi_system.c` | `observe(at) -> slot`: `docs/intern/abi/abi_system.c.md`, *Functions*. |
| `abi_spawn` | `src/abi/abi_calls.c` | `spawn() -> id`: `docs/intern/abi/abi_calls.c.md`, *Functions*. |
| `abi_destroy` | `src/abi/abi_calls.c` | `destroy(id)`: `docs/intern/abi/abi_calls.c.md`, *Functions*. |
| `abi_attach` | `src/abi/abi_calls.c` | `attach(id, slot, ptr)`: `docs/intern/abi/abi_calls.c.md`, *Functions*. |
| `abi_detach` | `src/abi/abi_calls.c` | `detach(id, slot)`: `docs/intern/abi/abi_calls.c.md`, *Functions*. |
| `abi_check_written` | `src/abi/abi_calls.c` | The type of a slot, if the module may change it: `docs/intern/abi/abi_calls.c.md`, *Functions*. |
| `abi_resize` | `src/abi/abi_resize.c` | `resize(at)`: `docs/intern/abi/abi_resize.c.md`, *Functions*. |
| `abi_send` | `src/abi/abi_message.c` | `send(slot, ptr)`: `docs/intern/abi/abi_message.c.md`, *Functions*. |
| `abi_check_events` | `src/abi/abi_message.c` | Checks the events of an observer: `docs/intern/abi/abi_message.c.md`, *Functions*. |
| `abi_queue_lists` | `src/abi/abi_queue_lists.c` | Queues an attach with its list items: `docs/intern/abi/abi_queue_lists.c.md`, *Functions*. |
| `abi_alloc` | `src/abi/abi_alloc.c` | `alloc(len) -> offset`: `docs/intern/abi/abi_alloc.c.md`, *Functions*. |
| `abi_describe` | `src/abi/abi_describe.c` | `describe(at) -> size`: `docs/intern/abi/abi_describe.c.md`, *Functions*. |
| `abi_find` | `src/abi/abi_find.c` | `find(at) -> slot`: `docs/intern/abi/abi_find.c.md`, *Functions*. |
| `abi_alloc_whole` | `src/abi/abi_slice.c` | `alloc`, refused in a slice: `docs/intern/abi/abi_slice.c.md`, *Functions*. |
| `abi_find_whole` | `src/abi/abi_slice.c` | `find`, refused in a slice: `docs/intern/abi/abi_slice.c.md`, *Functions*. |
| `abi_queued` | `src/abi/abi_queued.c` | `queued(out, len) -> size`: `docs/intern/abi/abi_queued.c.md`, *Functions*. |
| `abi_holders` | `src/abi/abi_holders.c` | `holders(at) -> count`: `docs/intern/abi/abi_holders.c.md`, *Functions*. |
| `abi_clone` | `src/abi/abi_clone.c` | `clone(at) -> count`: `docs/intern/abi/abi_clone.c.md`, *Functions*. |
| `abi_get_relaid` | `src/abi/abi_moved.c` | The type of a field that the reload laid out again: `docs/intern/abi/abi_moved.c.md`, *Functions*. |
| `abi_rows_of` | `src/abi/abi.h` | The type in storage that has the rows of a declared type. |
| `abi_check_rows` | `src/abi/abi_move.c` | Checks a type that replaces another on the rows of now: `docs/intern/abi/abi_move.c.md`, *The rows that count*. |
| `abi_count_losses` | `src/abi/abi_move.c` | Counts the rows of each accepted loss again: `docs/intern/abi/abi_move.c.md`, *Functions*. |
| `abi_check_clone` | `src/abi/abi_clone_check.c` | Checks a clone before it is queued: `docs/intern/abi/abi_clone_check.c.md`, *Functions*. |
| `abi_get_stated` | `src/abi/abi_struct.c` | Finds the struct of an entry, and checks its size: `docs/intern/abi/abi_struct.c.md`, *Functions*. |
| `abi_list_types` | `src/abi/abi_listed.c` | Makes the list of `describe` again: `docs/intern/abi/abi_listed.c.md`, *Functions*. |
| `abi_grow_types` | `src/abi/abi_listed.c` | Gives room for 1 more type, and makes the list again: `docs/intern/abi/abi_listed.c.md`, *Functions*. |
