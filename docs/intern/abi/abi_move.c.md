# src/abi/abi_move.c

This file tells which storage layouts a reload may move a type to.

## A move to another storage layout

A reload whose `declare` states another storage layout moves the component to it.
Only the one module that declares the component may move it: `docs/intern/abi/abi_replace.c.md`, *Shared and exclusive*.

```text
from         to             what becomes of the values
any          a table, a     every entity that carries it keeps its value;
             sparse set,    as a toggle, each row is on
             direct-indexed
             or a toggle
any          a singleton    no entity carries it: the singleton has no value;
                            one does: its value is the value of the singleton;
                            more than one: refused, since nothing says which
any          a message      no entity carries it: it is the new message;
                            else refused: no entity carries a message
a message    any            the messages go; no entity carries the component
a singleton  any            refused: there is no entity to carry it
a toggle     any other      a row that is off is carried like the rest, with its value
```

When the component leaves a toggle, which rows were off is lost.
The reload is refused, naming the component and how many rows are off, unless the name of the component is among its losses.
The value is kept, and the `reload` of the module, which runs next, can detach what it does not want.
No observer hears a move: `docs/extern/bridge_abi.h.md`, *When a type changes*.

Storage writes the rows again: `docs/intern/storage/storage_moving.h.md`.
All the rows move or none do: `docs/intern/reload/reload_rows.c.md`, *All the rows or none*.

## The rows that count

The checks run in the `declare` of the new instance. No change waits then: `docs/intern/reload/reload_waiting.c.md`.
Beside an old instance that still runs, its `shutdown` comes later and can add rows. So `src/reload/reload_recheck.c` runs the checks again after it.

`abi_count_losses` then counts each accepted loss again, for the records of the reload. A loss that has no row any more is no fault then, and no record tells of it.
Each loss has its type then: `docs/intern/module/module_start.c.md` refuses one that no declare used.

## Where the rows are

In a reload, a type that replaces another has no row before the move. `abi_rows_of` gives the type that has them: the replaced one.
Each question about the rows of a declared type goes through it: the checks here, the move, `holders` and `clone`.

## Functions

| Function | Result |
| --- | --- |
| `refuse_carried` | Refuses a move to a singleton from more than one carrier, and a move to a message from any. 1 with a refusal. |
| `abi_refuse_lost` | Refuses the losses of `lost` of the type, if `rows` is not 0. 1 with a refusal. |
| `abi_check_rows` | Runs the checks of `declare` again for a type that replaces another. 1 with a refusal. |
| `abi_count_losses` | Counts the rows of each accepted loss of a module again. |
| `abi_check_move` | Refuses a move that the table of *A move to another storage layout* refuses, and a loss of a toggle that is not accepted. 1 with a refusal. |
