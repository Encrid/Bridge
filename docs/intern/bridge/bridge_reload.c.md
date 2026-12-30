# src/bridge/bridge_reload.c

This file reloads a module: a new instance takes the place of the old one, over the storage that stays.
`docs/intern/module/module.h.md`, *Between phases only*, tells when a reload is legal.

## The steps of a reload

1. Refuse what a load refuses from the config, and what a reload alone is refused for: `src/reload/reload_check.c`.
2. Grow the share of the persistent arena to what the reload states: `src/reload/reload_share.c`.
3. If changes wait, run their barrier: `docs/intern/reload/reload_waiting.c.md`.
4. Make the record of the new instance.
5. If the backend cannot hold two instances, shut the old instance down and destroy it.
6. Take the systems of the old instance out of storage.
7. Let the new record take over from the old record.
8. Make the new image, instance and private memory, and call `reload` of the new instance.
9. Build the schedule again, with the same refusal as a load.
10. If step 5 did not end the old instance, try the move of the rows. Then shut the old instance down and destroy it.
11. Move the rows of each replaced type to the type that replaces it: `src/reload/reload_rows.c`.
12. Put the new record in the place of the old one.
13. Let the world run again, if it waits for this module, and run a barrier.

The config alone can refuse step 2, so it comes before the barrier. A refusal of step 3 or 4 gives the growth back.

Steps 4 and 7 are in `src/reload/reload_record.c`. A failure in steps 8 to 11 goes to `src/reload/reload_fail.c`.
On each backend, the changes of the `shutdown` apply to the types of before, and the rows move after that.
With `BACKEND_SIDE_BY_SIDE`, the old instance is untouched until the `shutdown` of step 10.
So a reload that fails before it leaves the module as it ran.

The try of step 10 takes the memory and the room of the move. So after it, only a change that this `shutdown` queued can refuse step 11.
Like a load, `bridge_reload` gives 1 if the world has stopped, since a module that nothing will ever run did not reload.

## Two instances at once

A process cannot hold two copies of one library.
So on a backend that does not state `BACKEND_SIDE_BY_SIDE`, the old instance goes first: its `shutdown`, then its instance and its image.
Then the new image opens, and its `reload` runs.
A failure after this has no old instance to keep.

## What a reload keeps and changes

A reload has one mode, and it keeps the components: storage stays, which is the point of a reload.
An unload and then a load is the way that loses the components, and its verbs say so.
`reload` is not `init` again: `init` starts from nothing, and `reload` starts over what exists.
The `reload` of the new instance declares and registers as `init` did, and does nothing else.
A component whose layout changed gets its values across: `docs/intern/abi/abi_relay.c.md`, *What each change does*.

What a reload may change is what belongs to the instance.
The new config brings the work limit, the memory limit, the timeouts, the log level and the three sizes of the private memory.
It brings `spawns` and the grants too, and `persistent`, which only grows.
A component that the new instance no longer declares goes as at an unload: `docs/intern/module/module_types.c.md`, *The policies at unload*.
A type that this reload replaced and that nothing holds goes then: `docs/intern/module/module_replaced.c.md`.

The settings are not seeded again, since after `init` the settings component is the state.
If the new instance no longer declares the settings component, the record forgets it: its value went by its policy.
If the reload lays the settings component out again, the new type of its name is the settings component of the record.
2 modules of a group can declare it. So `find_config` goes by the name, and it runs before the old types go.

The systems of the old instance leave storage before the new instance registers its own, in the places that those had.
So a reload needs no room for the systems of a module twice: `src/abi/abi_alloc.c`.
The new record takes the place of the old one in the list of modules, so the order of the loads stays.
`docs/intern/reload/reload_record.c.md`, *What the new record takes over*, tells what else the new record takes.

## One supply of ids and bytes

The `shutdown` of the old instance can spawn and allocate, and so can the `reload` of the new one.
Step 7 comes after the shutdown of step 5, so the new record takes the ids and the bytes that the shutdown left.
In the shutdown of step 10, `lender` of the old record is the new record, and `spawn` and `alloc` take from it.
So the two instances never get the same id or the same bytes.

The changes that the `shutdown` queues apply at once, but the queue of the new instance waits for the barrier of step 13.
So the apply of the `shutdown` ends the hold only on the ids that the old instance took, which follow `lent` in the block.
An id that the `reload` of the new instance took stays held.
The old instance can guess it, but a `destroy` of a held id is barred, and an `attach` is not applied.
Else an entity that a waiting `clone` makes could die, or get a component, before its copy comes.

## Functions

| Function | Result |
| --- | --- |
| `reload_retire` | Without `BACKEND_SIDE_BY_SIDE`, shuts the old instance down and destroys it. Then takes its systems out of storage. |
| `find_config` | Finds the settings component among the types of the new instance, by its name. Forgets it if the new instance no longer declares it. |
| `reload_swap` | Puts the new record where the old one was, and notes it and its workers on the work list. Releases what the new instance no longer declares, and discards the old record. |
| `start_new` | Starts the new instance with `reload`, builds the schedule again, and moves the rows. 1, with why in the reload, if one fails. |
| `bridge_reload_now` | Reloads a module. 0 if the new instance and the world run, and 1 if not. |
