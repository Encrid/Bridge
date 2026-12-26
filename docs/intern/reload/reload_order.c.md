# src/reload/reload_order.c

This file puts the members of a group reload in the order in which they start.

## The order

The host gives the modules in a list. What a member sees at its start depends on the members before it: their new types, and the ids that they took.
So the members start in the order of the list of the modules of the world, which is the order of their load. A reload keeps the place of a module there.
Then each order of the list of the host gives the same answer, the same reason and the same world.

A module that found a type in a phase can be loaded before its first declarer. `docs/intern/reload/reload_lead.c.md` tells how it starts after it.

A name that no loaded module has goes last, by the bytes of the name. The check of the member refuses it, and the reason is the same for each list.

## A module named twice

The version of an identity does not select a module, so 2 members with another version can name 1 module.
Members with 1 old instance have 1 place, so they are neighbours after the sort. `reload_check_twice` refuses them before any other check.
Each of them can have another fault, and the fault of the first one would depend on the list.

## Functions

| Function | Result |
| --- | --- |
| `get_name` | The identity that the host stated for a member, or an empty text for none. |
| `goes_before` | Whether a member starts before another one. |
| `is_same` | Whether 2 members have 1 old instance, or 1 name if none has an old instance. |
| `reload_check_twice` | Refuses a list with 2 neighbours that name 1 module. |
| `reload_order` | Fills the records of the members, each with its old instance, in the order of their start. |
