# src/abi/abi_fields.c

This file walks the fields of a layout, at each depth of its structs and arrays.

## One walk

The number of the fields of a kind sizes a list, and a second pass fills it. Both are this walk with the same mask of kinds, so they agree.
A struct of an array holds the same fields in each item. If the first item gives none, the walk leaves the others.
Each field it looks for takes 8 bytes: a reference, the head of a list or a string. So that is the step in an array of them.

## Functions

| Function | Result |
| --- | --- |
| `walk_struct` | Walks each item of a field of a struct, whose first item is at `at`. |
| `walk_items` | Gives each item of 1 field to `found`, if its kind is in the mask. |
| `abi_walk_fields` | Calls `found` with each item of the kinds in the mask and its offset, from `base`. Gives how many there are. With no `found`, it counts only. |
| `abi_count_in` | How many items of the kinds in the mask `kinds` a layout holds. |
