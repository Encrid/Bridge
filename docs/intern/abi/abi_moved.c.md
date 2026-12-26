# src/abi/abi_moved.c

This file tells what a reload may not change of a type.
It may not change a type that the rows of another module hold.
`docs/intern/abi/abi_move.c.md` tells the storage layouts that a type may move to.

## A type that other rows hold

A type with a field of another type holds values of that type in its rows.
If another loaded module declares such a type, no reload of somebody else may change the type of the field.
`abi_find_holder` finds such a type, and the module that declares it, for the refusal.
It skips the instance that the reload replaces. For a module that a group reload is replacing, it takes the new instance, if that one started: `docs/intern/abi/abi_names.c.md`, *Who else declares a type*.

The module that reloads is not in the list of modules yet: it declares only in its first call, before it is linked. So `find_declarer` looks at its types first.

When this reload lays a type out again, it also lays out each type with a field of it. The text of such a type can be the same.
A field type that only moved to another storage layout, or an enum with one constant more, changes no byte of it.
So such a type stays, and names the new type at the end of the reload: `docs/intern/reload/reload_settle.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `abi_names_relaid` | Whether a field of a type names a type that this reload laid out again: one with `runs`. |
| `has_field_of` | Whether a type has a field of type `c`. |
| `find_declarer` | The module that reloads if it declared the type already, else the first one that `abi_find_rival` gives. nullptr if none. |
| `abi_find_holder` | A type with a field of type `c` that a new instance or another loaded module declares, and that module in `by`. nullptr if none. |
