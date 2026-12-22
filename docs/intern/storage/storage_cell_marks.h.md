# src/storage/storage_cell_marks.h

This file states a mark for each slot of the section 6, the cells outside the tables: `docs/decisions/row_deltas.md`.

## The marks

`cell_marks` of storage holds 2 marks for each type, by `2 * id + kind`, or null.
Kind 0 is the cells of a direct-indexed type. Kind 1 is the list cells of a type with lists.
Each slot has a stamp in `cell_stamps`: `docs/intern/storage/storage_page.h.md`.
A mark is one block of memory: the `cell_mark_t`, then a tick for each holder, then a copy of each holder.

| Field of `cell_mark_t` | Content |
| --- | --- |
| `holders` | The holders at the last refresh: `high`, or 1 for a singleton. |
| `born` | The first tick of this mark: the tick before its first refresh. |
| `size`, `toggle` | The bytes of a value, and whether a byte of a bit follows it. |
| `ticks` | For each holder, the last tick at which its bytes differed from the copy. |
| `bytes` | The copy of each holder. |

A direct-indexed cell takes its value, then its given bit as one byte. A list cell takes the `bridge_list_cell_t` of each list of the type.

## Functions

| Function | Result |
| --- | --- |
| `cell_width` | Gives the bytes of the copy of one holder. |
| `cell_source` | Gives the source and the holders of a mark. False when the type has no such cells. |
| `get_cell_mark` | Gives the mark of a slot, or null. |
| `get_type_sum` | Gives a sum of the kind, the size, the lists and the list record of each type. |

It also declares `storage_mark_cells` and `storage_drop_cell_marks`: `docs/intern/storage/storage_cell_marks.c.md`.
