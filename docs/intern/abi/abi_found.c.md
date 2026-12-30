# src/abi/abi_found.c

This file handles a type that a module found with `find` and then declares another way at a reload.

## The slot of the old type

A new instance can find a type before it declares it. The slot then names the type of the old instance.
If the declaration has another layout, a new type takes the place of the old one: `docs/intern/abi/abi_replace.c.md`.
The slot must then name the new type, since `declare` gives a module 1 slot for each name.

A system that the module added in between, or an observer of it, has terms of the old type, and storage matched them.
The declaration is refused then, since those terms would name a type that goes at the end of the reload.

A change that the module queued in between, for example an `attach`, holds the old type too. The barrier applies the queue after the reload, when that type is gone.
So the declaration is refused then too. A module declares a type first, and then changes its values.
A `destroy` and a `clone` name no type, so they refuse nothing.

## Functions

| Function | Result |
| --- | --- |
| `abi_declares` | Whether a module declared a type, and did not only find it: the policy of its slot is not 0. |
| `is_user` | Whether a system or an observer has a term or a change of a type. |
| `is_queued` | Whether a queued change of the module names a type. |
| `abi_check_found` | Refuses the declaration if `is_user` finds a use of the old type in the module, or if `is_queued` finds a change of it. |
| `abi_take_found` | Gives a slot of the old type to the new one, with its count of users and its sets of `writable`. |
