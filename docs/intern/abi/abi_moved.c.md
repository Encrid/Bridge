# src/abi/abi_moved.c

This file tells what a reload may not change of a type.
It may not change a type that the rows of another module hold.
`docs/intern/abi/abi_move.c.md` tells the storage layouts that a type may move to.

## A type that other rows hold

A type with a field of another type holds values of that type in its rows.
If another loaded module declares such a type, no reload of somebody else may change the type of the field.
`abi_find_holder` finds such a type, and the module that holds it, for the refusal. That module declares it or found it.
It skips the instance that the reload replaces. For a module that a group reload is replacing, it takes the new instance, if that one started: `docs/intern/abi/abi_names.c.md`, *Who else uses a type*.

The look goes to each depth: a struct holds the values of each struct below it. The type in between can be one that no module declares.
`level` of a type tells its distance from `c`, and the look takes the types level by level. So the nearest holder is in the refusal.

A type gets its level once, also if many ways lead to it. Each step but the last gives a level to 1 type or more, so there are at most as many steps as types.
It takes no memory, since the level is in the record of the type.

A type that no module declares, and that no declared type holds, refuses nothing. An old record thus never blocks a reload.
A type that a module outside of the reload only found counts as declared here, since that module reads it with the old layout.

The module that reloads is not in the list of modules yet: it declares only in its first call, before it is linked. So `find_declarer` looks at its types first.

When this reload lays a type out again, it also lays out each type with a field of it. The text of such a type can be the same.
A field type that only moved to another storage layout, or an enum with one constant more, changes no byte of it.
So such a type stays, and names the new type at the end of the reload: `docs/intern/reload/reload_settle.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `abi_get_relaid` | The first field type of a type that this reload laid out again: one with `runs`. Null if there is none. |
| `has_field_at` | Whether a type has a field of a type of one level. |
| `find_declarer` | The module that reloads if it declared the type already, else the first one that `abi_find_rival` gives. nullptr if none. |
| `find_at` | Gives the next level to each type with a field of the level before. Its result is the first one that another module declares. |
| `abi_find_holder` | The nearest type with a field of type `c`, at any depth, that a new instance or another loaded module declares. That module is in `by`. nullptr if none. |
