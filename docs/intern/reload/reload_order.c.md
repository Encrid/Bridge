# src/reload/reload_order.c

This file puts the members of a group reload in the order in which they start.

## The order

The host gives the modules in a list. What a member sees at its start depends on the members before it: their new types, and the ids that they took.
So the members start in the order of the list of the modules of the world, which is the order of their load. A reload keeps the place of a module there.
Then each order of the list of the host gives the same answer, the same reason and the same world.

A module that finds or describes a type was loaded after its first declarer, so it sees the new declaration.

A name that no loaded module has goes last, by the bytes of the name. The check of the member refuses it, and the reason is the same for each list.

## Functions

| Function | Result |
| --- | --- |
| `get_name` | The identity that the host stated for a member, or an empty text for none. |
| `goes_before` | Whether a member starts before another one. |
| `reload_order` | Fills the records of the members, each with its old instance, in the order of their start. |
