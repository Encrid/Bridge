# src/module/module_types.c

This file stops the declarations of a module: the components that it declared leave with it.

## The policies at unload

An unload drops the components that only the module declared, and keeps the components that other modules declare too.
For each component, its author states at `declare` what becomes of the entities that carry it, with `on_unload`:

| Policy | What happens |
| --- | --- |
| `strip` | The component is removed. The entity stays, even with nothing left on it, but a husk with nothing left goes. |
| `sweep` | The component is removed. An entity left with no component is destroyed. |
| `delete` | Each entity that has the component is destroyed, as a destroy does. |

No single answer fits, so the author states it.
An entity has no owner, because several modules put components on one, so it cannot die with the module that spawned it.
Its id sits as a plain `u64` in memories that Bridge cannot trace, so it cannot be collected when nothing reaches it.
But the author knows what the component is: an attribute of something that exists anyway, or the reason that the entity exists.

`sweep` exists because no module can list every entity: a query needs terms.
An entity with no component and no id that anybody keeps could never be destroyed, and it would count against `[budget] entities` for ever.
`delete` takes the components of other modules on those entities with it, but those that a destroy keeps.
Its author states that at `declare`.

A husk is the exception to `strip`: `docs/extern/bridge_abi.h.md`, *A husk*.
It carries only the components that modules keep, so that they can release what they hold.
When the last of them goes, no module can write a component of the husk, so no module can detach one or destroy it.
Its index would never come back, so storage destroys it under each policy.

A `delete` is a destroy, so a component that another loaded module keeps at a destroy stays, on a husk.
That module can then release what it keeps, after each destroy of the entity, also the destroy of an unload.
The husk needs room in a table, and an entity with no room loses only the component: `docs/intern/storage/storage_drop.c.md`, *By layout*.

The policy that applies is that of the module that unloads, and only when it is the last to declare the component.
Two declarers need not agree, because the first to leave drops nothing.
A stored id of an entity that `sweep` or `delete` destroyed is refused as stale, by its generation.
The id of a husk stays good: `docs/extern/bridge_abi.h.md`, *A husk*.
`docs/extern/bridge_abi.h.md`, *bridge_on_unload*, tells how an entity outlives the unload of another module.
How storage drops the rows is in `src/storage/storage_drop.c`.

After the drop, storage mends the index of references: `docs/intern/storage/storage_ref_mend.c.md`.

## The steps

`module_release_types` first counts the types that `find` asked for as slots, so it releases them too.
Then it works in two passes.
The first pass takes each type that only this module declares out of `husk_types` and out of the set of `get_uncopied`, with `storage_let_keep`. A slot of `find` declares nothing, so it skips it.
Thus a delete in the second pass leaves a husk only for the components that another loaded module keeps.
The first pass changes no count of declarers, else `module_delete_type` could free a record before the second pass reaches it.

The second pass releases the types from the last declared to the first, because a type is used by what was declared after it.
For each type:

1. Lower the count of its declarers by one, or of its users for a slot of `find`. If others still declare it, stop.
2. Drop its rows by the policy of the module, if a policy applies. Then free each empty table: `docs/extern/bridge.h.md`, *The empty tables*.
3. If no field of another type names it, delete its record. If it replaced a type in a reload that failed, that type has its name again.
4. Mark that the layout of the world moved.

No policy applies after a load that failed: nothing can carry a component that was never applied.
So the empty tables stay too, as a refused load changes nothing.

A slot of `find` has no policy, but its module can attach the type after the last declarer went.
So `module_delete_type` drops the rows as `strip` does, before the type leaves storage.
The last one that lets the type go can be a declarer, a finder or a field of another type.
Then no table holds a type that is gone.

A type that a field of another component still names stays as a type. So does a type that a module found.
Deleting a record takes the type out of storage and out of the list of the world.
It also lets go of the types that its fields name, and each of those goes too when nothing else declares or names it.

## Functions

| Function | Result |
| --- | --- |
| `unlist_type` | Takes a type out of the list of the world: the last type takes its place. Then it makes the list of `describe` again. |
| `drop_rows` | Drops the rows of a type by a policy, mends the references and frees the empty tables. A policy of 0 does nothing. |
| `module_delete_type` | Drops the rows that a type still has, if `drops` is true. Then deletes its record, with what storage knows of it and its hold on the types that its fields name. |
| `release_type` | Stops one declaration of a type, or one slot of `find`. The last declarer applies its policy. A policy of zero is a load that failed. |
| `module_release_types` | Takes each type that only the module declares out of `husk_types`. Then stops the declarations of the module, last declared first. With `by_policy` false, no policy applies. |
