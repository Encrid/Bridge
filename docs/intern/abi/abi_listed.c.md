# src/abi/abi_listed.c

This file keeps the list of `describe`: the types of the world, sorted by the bytes of their names.

## The list

The list holds each declared type that a reload did not replace.
A type that a reload replaced stays in the types of the world until its module goes, but it leaves the list at once.
Thus a module that `describe` serves during a reload sees the new declaration.

The list is made again each time it can change:

- `src/abi/abi_make.c` makes it again after it keeps a new type. A type that the new one replaces leaves it then.
- `src/module/module_types.c` makes it again after it takes a type out of the types of the world.

A failed reload gives back the type that it replaced, and takes out the type that it made. Thus the second point makes the list again.
The types change only between the phases, so a call of `describe` in a phase reads a list that nothing writes.
The list needs no lock, and nothing is allocated for it in a phase.

The host names a type by its index in the list: `docs/extern/bridge.h.md`, *Reading the world*.

`abi_grow_types` gives room for 1 more type, with 1 `realloc` for the types and the list.
The list is the second half of that block, so it has as much room as the types, and needs no allocation of its own.
It is made again at once, since the `realloc` can move the block.

## The order

The list is sorted with `qsort` and `strcmp`. `strcmp` compares the bytes as unsigned, so the order does not depend on the machine.
Thus the loads, in any order, give the same list. No two types of the list have one name.

A name is found by a binary search, and nothing else looks for one: a declaration, a field, `find`, `describe` and an image use it. So a replaced type is hidden from all of them at once.
The name comes with its length, and no copy is made. One with a zero byte is no name of the list. An index is a place of the list.

## Functions

| Function | Result |
| --- | --- |
| `compare_names` | The order of two types by the bytes of their names. |
| `abi_list_types` | Makes the list again from the types of the world, and sorts it. |
| `compare_name` | The order of a name of `len` bytes and the name of a type. |
| `abi_find_listed` | The type of the list that has a name of `len` bytes, by a binary search. Null if there is none. |
| `abi_grow_types` | Grows the block of the types by 1 place, then makes the list again. Null when there is no memory. |
