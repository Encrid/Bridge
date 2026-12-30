# src/reload/reload_fail.c

This file handles a reload that failed: it takes the new instance back out, and keeps the old instance or stops the module.

## The new instance taken out

First, Bridge gives the lines that the new instance wrote to the sink of the host, if the instance has its private memory.
Then a record says that the module was not reloaded, and why. Bridge says it once, and does not try the reload again.
Then the new instance goes back out:

1. Run its `shutdown`, if its `reload` gave 0 and it has one.
2. Take its systems and observers out of storage.
3. Give the ids and the share back, if the old instance took from them: `docs/intern/reload/reload_return.c.md`.
4. Mark each type that it would have replaced as not replaced. Those rows stay as they are, under the type that they have.
5. Release what the new instance declared, with no policy.
6. Give back what the reload added to the share of the persistent arena.
7. Give the ids of its new workers back, if the old instance was not shut down: `docs/intern/storage/storage_ids_back.c.md`.
8. Discard the new record. The ids and the entities are still those of the old record.

Step 1 runs before step 8 destroys the new instance, and before step 6, since a `shutdown` can allocate.
`docs/intern/module/module_shutdown.c.md`, *A new instance that fails*, gives its condition, its timeout and its error.
An old instance that is shut down can name an id of a new worker in its last changes, and nobody got that id yet.
So after them, step 8 destroys these ids, and that mends each reference to one: `storage_release`.
The `shutdown` runs for all members of a group or for none. So 1 value, `ended`, tells it for each of them.

The ids and the share of the new record are copies until the swap: `docs/intern/reload/reload_record.c.md`.
So the `shutdown` of the new instance takes nothing from the old record, and nothing that it queued is applied.

The schedule without the systems of the new instance was built before, so the rebuild cannot be refused.

## The old instance kept

If the old instance still runs, it is kept, and its systems go back into storage as they were.
Their places are free, because the systems of the new instance were dropped.

## The module stopped

If the old instance was shut down before, there is none to keep. That is so in 2 cases:

- The backend cannot hold both instances.
- A change that the `shutdown` queued made the move of the rows impossible: `docs/intern/reload/reload_rows.c.md`, *The order around the shutdown*.

The module stays, stopped, with everything that it declared: its record, its components and their rows.
A reload is a call that means "keep running", and such a call never discards data.
The module has no code, so it runs nothing, and `bridge_list_modules` shows it stopped.
If it states `fail` in `on_error`, the world stops too: `docs/intern/bridge/bridge_stop.c.md`, *A stopped world*.
A reload with an artifact that works brings the module back over the same rows, and an unload is what ends it.

The `shutdown` of the old instance already applied its changes, with no barrier after it: `docs/intern/module/module_shutdown.c.md`.
So a block of ids can name an id that was handed out, or that died.
The spans of the other modules can name rows that moved.
`reload_fail` then runs the barrier that a reload that works ends with: `docs/intern/bridge/bridge_reload.c.md`.
The barrier refills each block, publishes the spans again, and advances the tick, so a delta since the failed reload is whole.

The observers of the other modules hear there each change and each message of that `shutdown`, once, as they do in a reload that works.
They can fail, so this barrier can stop a module, or the world.
It runs also when the lost module just stopped the world, as the barrier of a phase does.

## Functions

| Function | Result |
| --- | --- |
| `reload_undo_member` | Takes the new instance of a member of a list back out. Then puts the systems of its old instance back, or stops the module if the old one ended. |
| `reload_undo` | Takes the new instance back out: its systems, its types, and what the reload added to the share. Runs its `shutdown` first, if its `reload` gave 0 and it has one. |
| `keep_old` | Puts the systems of the old instance back in storage, as they were. |
| `stop_old` | Drops the systems of the module and marks it stopped, with what it declared kept. Says so, and calls `bridge_stop` if its `on_error` is `fail`. |
| `reload_fail` | Gives the lines that the new instance wrote, and says that the reload failed. Takes the new instance out, then keeps the old instance, or stops the module and runs a barrier. Gives 1. |
