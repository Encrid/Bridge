# src/storage/storage_tell.h

This header destroys an entity, and tells each observer what it is owed for an entity.
It compares what the entity carried with what it carries.

## What an observer is owed

An observer runs when what its terms describe changes for an entity.
It asks for some of 3 events: `BRIDGE_ON_ENTER`, `BRIDGE_ON_LEAVE` and `BRIDGE_ON_ATTACH`.
Storage tells it what the barrier made of an entity, and not each change asked of it.
That is the difference between what the entity carried before the barrier and what it carries after:

| The entity | Event |
| --- | --- |
| Its set did not match the terms before the barrier, and matches them after. | Enter. |
| Its set matched the terms before the barrier, and does not after, or the entity is gone. | Leave. |
| It matches the terms, and an attach of one of its terms that is not `BRIDGE_NOT` is still on it. | Attach, with enter if it matches only now. |

Enter and leave are about the terms of the observer, and not about what was done to the entity.
Attach is about the entry `attach`, and not about a value.
Storage does not hear of a write in place, so the write raises nothing.
An entity that carries nothing is in no table, and matches nothing.

So an observer of two terms hears an entity when it comes to carry both, by the attach that completes the pair.
An entity that gets a component and loses it in one phase is not heard.
The other cases are in `docs/extern/bridge_abi.h.md`, *observe*.
An observer hears an entity one time for each step of a barrier that changes it, with the events of that step.
The changes of the modules are 1 step. A cascade is a later one, and so is each type that an unload removes.

Storage tells the observers in their order: `docs/intern/storage/storage_terms.c.md`, *A record of terms*.

A husk is not gone after its destroy, at a barrier or at a delete: it carries the types of `husk_types` that it had.
Thus an observer whose terms that set still matches hears no leave.
An observer with a term of `BRIDGE_NOT` can hear the husk enter, when the destroy removes the type of that term.
An entity that one phase made and destroyed is heard as a husk that enters, if it keeps a type.
The husk goes at the barrier that leaves it nothing, and each observer that it matched then hears a leave.

## Functions

| Function | Result |
| --- | --- |
| `is_alive` | Gives whether the entity of an id exists. Its index is not 0, storage used it, its table in `index` is not `DEAD`, and it has the generation of the id. An id in the block of a module counts as alive here, also when nobody got it. `is_held` does not part the 2 cases: it is true until the next hand-out. For an id from outside, see `is_unspawned` in `docs/intern/storage/storage_host_value.c.md`. |
| `leave_apart` | Takes the entity at `index` out of each sparse set it is in, and takes from it each direct-indexed value. |
| `kill_entity` | Makes the entity at `index` gone: its row, and its index, which comes back with the next generation. The entity index shows `DEAD`, and the generation goes back to 1 before it reaches `DEAD`. It also clears the bit of the index in `husks`, and stamps the page of the index. An index of a range goes back to its range with `row` 0, and each other index goes to the free list. |
| `get_owed` | Gives what one observer is owed for an entity, as the table above says, limited to the events it asked for. Each caller gives the set `before` of storage, so it is never null. |
| `tell_observers` | Calls `heard` of each observer that is owed something for an entity, in the order the observers came. For `BRIDGE_ON_LEAVE`, it gives `olds`: where the value of each term is, before the rows move. |
