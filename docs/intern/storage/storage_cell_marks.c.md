# src/storage/storage_cell_marks.c

This file refreshes and drops the mark of each slot of the section 6: `docs/intern/storage/storage_cell_marks.h.md`.

## The refresh

`storage_mark_rows` calls it after the tables, at each take: `docs/intern/storage/storage_marks.c.md`.
A slot with no stamp since the last refresh keeps its copy and its ticks, and the refresh reads none of its cells.
Else the refresh compares each holder of the slot with its copy.
When the holders change and the slot has no stamp, the new block copies each old holder, and compares only the new ones.

A holder takes the new tick when its bytes differ, or when the old copy has no such holder. Each other holder keeps its tick.
When the size of the cells changes, the new mark takes no old tick, and `born` takes the new tick.
The kind of the cells never changes: an even slot is for cells with bits, and an odd one for lists.
When an allocation fails, the refresh gives false, and the caller drops each mark.

The refresh also sums the layout of the types. When the sum differs, or the marks are new, `typed` takes the new tick.
A delta then holds its section 6 whole: `docs/intern/storage/storage_image_cell_part.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `make_mark` | Allocates the mark of `holders` holders. Null when the allocation fails. |
| `compare_cells` | Gives each holder its copy and its tick, from the old mark. |
| `refresh_cells` | Frees the mark of a slot, or compares it in place, or makes a new one. False when an allocation fails. |
| `storage_drop_cell_marks` | Frees each mark and `cell_marks`. |
| `storage_mark_cells` | Refreshes the mark of each slot. False when an allocation fails. |
