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

A type with a field of a type that this reload made anew is laid out again, though its own text is the same.
What a reload makes anew of a type, it makes of every type that has a field of it.

## Functions

| Function | Result |
| --- | --- |
| `abi_names_superseded` | Whether a field of a type names a type that this reload made anew. |
| `has_field_of` | Whether a type has a field of type `c`. |
| `find_declarer` | The module that reloads if it declared the type already, else the first one that `abi_find_rival` gives. nullptr if none. |
| `abi_find_holder` | A type with a field of type `c` that a new instance or another loaded module declares, and that module in `by`. nullptr if none. |
