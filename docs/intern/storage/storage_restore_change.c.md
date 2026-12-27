# src/storage/storage_restore_change.c

This file reads one queued change and the spawn ids of a module, for `docs/intern/storage/storage_restore_modules.c.md`.

## The checks

A change names its type by storage id, and the type must be among the types that the module declared.
Each op has its rules. A destroy has no value. A clone holds pairs of 16 bytes.

A send needs a message type and the id 0, and holds a value of its type. No other op may name a message type.
An attach, a detach and a resize need a type that the module may write.

A singleton needs the id 0, and each other type an id that is not 0. These are the rules of `check_owner` at the enqueue.
An attach holds a value of its type, and a type with lists holds its items after it.
The value must then keep its own rules: `docs/intern/storage/storage_restore_payload.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `find_declared` | Gives the declared type of a module at a storage id, and tells if the module may write it. It leaves out the slots found in a phase, as no change that waits names one. A worker uses the slots of its module: its own counts are old after a find or an image, until its next job. |
| `is_change_fit` | Tells if the size of a change fits its op and its type. |
| `put_change` | Writes a change and its value into the queue. |
| `storage_restore_change` | Reads one change. Gives its length in the queue, or 0 after a refusal. |
| `storage_restore_ids` | Reads the ids of a spawn block. Clears `ids_log` and sets its tick, so the next delta holds the whole block. |
