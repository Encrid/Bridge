# src/module/module_replaced.c

This file ends the types that a reload replaced and that nothing holds any more.

## A type with no declarer

The old type of a reload goes with the module that declared it: `docs/intern/module/module_types.c.md`, *The steps*.
But a reload can also replace a type that no module declares, which only a field of another type kept.
After the reload, that field names the new type, or is gone: `docs/intern/reload/reload_settle.c.md`.
Then nothing holds the old type, and no module is there to let it go.

So the end of a reload deletes each replaced type with no declarer and no user.

The delete also strips the type: it frees each empty table, and it takes the rows of each type that goes.
The rows of the old type moved, but an empty table of it can stay for `table_keep` barriers.
A type below it can go with it, and those rows did not move. A module that found that type gave them, and does not hold it any more.
Without the strip, a table named a type that the world no longer had, and the next barrier read it.

Without this, the type kept its place in the budget and its cells until the end of the world.
Its cells were in each image of the world, and no other world took such an image.

Such a type can keep another one in the same way.
So the search starts again after each type that goes.
In a group, the search runs after each old instance goes. A type that a later one still declares goes with that one.

## Functions

| Function | Result |
| --- | --- |
| `module_drop_replaced` | Looks for such types in the list of the world, and deletes each one. |
