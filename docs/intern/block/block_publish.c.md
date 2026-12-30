# src/block/block_publish.c

This file publishes the spans of the running modules at a barrier, and stops a module whose spans no longer fit.

## The modules that it publishes

A module reads the cells of each table that carries one of its types, not only of the tables of its queries: `docs/extern/bridge_abi.h.md`, *Spans*.
The row counts and the blocks are in the table directory, which storage writes once for all modules.
So after a change of rows alone, `block_publish_all` publishes only the running modules of the work list: `docs/intern/block/block_work.c.md`.
Only their lists and their spans can change.

When the columns of a table moved, or the layout moved, it publishes each running module.
`storage_is_reshaped` tells that the columns of a table moved: `docs/intern/storage/storage_usage.c.md`.
A module then gets the cells of such a table only if it declares a type of the table: `docs/intern/storage/storage_cells.c.md`.
Both walks keep the order of the modules, so the records of stopped modules come in that order.

Each publish adds `BRIDGE_PUBLISHES()` to `published` of the module, which is 1 outside the test build: `docs/intern/bridge/bridge_ticks.h.md`.
A slice reads that count to know if its header and its spans are old: `docs/intern/schedule/schedule_slices.c.md`.

## A module that no longer fits

The header of a module tells how many table ids there are.
That number is `[budget] tables` and `[budget] sparse_sets`, and 1. It is fixed when the world is made, so one publish is enough.

The barrier stops a module whose span region cannot hold its spans, or the list of an observer: `docs/extern/bridge.h.md`, *The private memory*, and `docs/extern/bridge_abi.h.md`, *observe*.
Its record names the size of its spans, and the observer whose list did not fit.
If its `on_error` is `BRIDGE_FAIL`, the world stops too: `docs/intern/bridge/bridge_stop.c.md`.
If it ran on, its systems would run over tables that they were not told about.
A stopped module keeps its components, and storage writes nothing more for it after its call.

It comes back only as a new record, by a load or a reload, which storage writes as a whole.
Its `shutdown` still reads its components, so `block_show_last` writes its spans 1 time more before that call.
A slot that finds no room then is empty, and `block_show_last` says so before the call. The columns and the entity index are whole.
That record comes for a module that ran until then too. An earlier `shutdown` can make tables, and no barrier comes before the next one.

## The calls that a publish can meet

A module reads its view as long as a call into it runs, also when it is stopped. So `block_publish_all` skips a stopped module only if its `running` is null.
Look at this list before you add a call into a module, or a publish:

| The call | What happens to its view | The part of the tests |
| --- | --- | --- |
| An exclusive system | Each change publishes inside the call. A publish with no room stops the module, and each later one still writes its view. | `tight` |
| Another system, also a pinned one | Its changes only queue. The publish comes after the join of the batch. | `world`, `levels` |
| An observer | The barrier publishes first, and then it runs the observers. The next pass publishes after all of them ended. | `chain`, `olds` |
| `init` and `reload` | No publish comes before their end. The view stays the one of before the call. | `moved`, `versions` |
| `shutdown` | `block_show_last` writes the view before the call, and no publish comes before its end. | `olds`, `tight`, `outgrown` |
| A call of the host during another one, from its sink or another thread | It is refused. | `entered` |
| A call that fails, by a refused entry, an answer or a limit | A refused entry changes nothing. The failure only counts, and the module stops when a count gets to `max_system_failures`. | `answers`, `abi-fault` |
| The slices of a system | Each one only queues, in a private memory of its own. The apply comes after all of them. | `slices`, `workers` |

## Functions

| Function | Result |
| --- | --- |
| `stop_full` | Stops a module whose spans, or the list of whose observer `list`, no longer fit. Writes its record, and stops the world for `BRIDGE_FAIL`. |
| `is_read` | Whether a module that is no worker reads its view: it is not stopped, or a call of a system runs in it. |
| `block_publish_all` | Publishes the spans of each running module, or only of those on the work list when no table changed and the layout did not move. Stops a module whose spans do not fit. |
| `block_show_last` | Writes the whole view of a module that shuts down next, also of a stopped one, and the directory of the tables. Says so if a slot found no room. The layout counts as moved, so the next barrier writes the view of each other module. For an instance that no barrier saw, it writes only the view of that one. |
