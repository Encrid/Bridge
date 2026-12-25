# src/schema/schema_names.c

This file sorts names and finds one of them.
The names can come from a save that nobody checked, so the sort is a heap sort.
Its work has the same bound for each order.
The `qsort` of a C library can take the square of the count for an order that somebody made for it.

Two equal names keep the order of their places, so a lookup gives the first place.

## Functions

| Function | Result |
| --- | --- |
| `is_before` | Whether a name comes before another: by its bytes, then by its place. |
| `sink` | Moves a name down the heap to its place. |
| `schema_sort_names` | Sorts the names. |
| `schema_find_name` | The first place of a name, or `count` if no item has it. |
