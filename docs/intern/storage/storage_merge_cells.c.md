# src/storage/storage_merge_cells.c

This file joins the section 6 of a delta with the section 6 of the base: `docs/intern/storage/storage_merge.c.md`.

## The join

The delta starts with `parted` and a zero. When `parted` is 0, the join copies the rest of the section from the delta.

Else both streams hold the same types, in id order, so the join walks the types of storage.
For each type, it copies the 2 places of the type from the delta. The value of a singleton goes whole, from the delta.
Each slot reads the head that `docs/intern/storage/storage_image_cell_part.c.md` tells. A whole slot is copied.

A part takes the cells of the base, and puts the runs of the delta over them. A column of a part in the section 5 joins so too.

The holders of the base are `had`, and those of the delta are `top`. A holder past the base and in no run is 0. The checksum then refuses it.
The join refuses a `part` that is not 0 or 1, and runs in a whole slot. It refuses a head that is not 0 or 1, then 0. It refuses a part with no cells in the base.

## Functions

| Function | Result |
| --- | --- |
| `get_bits_bytes` | Gives the bytes of the given bits of `holders` holders, or 0. |
| `merge_slot` | Joins one slot, whole or a part. |
| `merge_single` | Copies the value of a singleton, and passes it in the base. |
| `merge_type` | Joins the cells of one type. |
| `storage_merge_cells` | Joins the section 6. |
