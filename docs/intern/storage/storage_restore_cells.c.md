# src/storage/storage_restore_cells.c

This file reads the cells kept out of the tables, the section 6 of an image: `docs/intern/storage/storage_image_cells.c.md`.

## The checks

The place of the cells and of the list record of a type must be inside the columns, on a column.
A type with no cells or no lists must have the place 0.
The pass that writes puts the bits of a direct type and the fields of a list record again, from the type.
It sets the cells past `high` to zero.

## Functions

| Function | Result |
| --- | --- |
| `is_place_fit` | Tells if a place of `len` bytes is inside the columns. |
| `put_record` | Writes the head of the cells of a direct type and the list record of a type. |
| `read_direct` | Reads the bits and the cells of a direct type up to `high`. |
| `read_type` | Reads the places and the cells of one type. |
| `storage_restore_cells` | Reads the section 6. |
