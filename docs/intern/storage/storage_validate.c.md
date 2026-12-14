# src/storage/storage_validate.c

This file hashes the column of each live table, and tells which column changed since it last looked.
The checksum pass uses it to find a write that no running system declared:
`docs/intern/schedule/schedule_validate.c.md`.

## What it covers

It hashes a column of each type that a live table keeps, from the first table.
A tag with no toggle hashes to a constant, so it never looks changed.
It also hashes the cells of each singleton and each direct-indexed type, in one hash for each type.
It does not hash the entity index or the string arena.
The index has its own cheap check, and a wrong string shows itself to whoever reads it.

A toggle column hashes its values and then the words of its bits, one bit for each row.
So a raw turn of a bit, under a term of `BRIDGE_READ`, changes the hash. The bits cost 1 byte for each 8 rows.

## The baseline

`col_hash` holds the last hash of each column, beside `columns` and with the same shape.
`storage_validate_scan` walks the live tables and scans each one. Then it hashes the cells that no table keeps: `docs/intern/storage/storage_validate_cells.c.md`.
A scan writes a hash that changed, and tells the caller the type of that column.
`storage_validate_baseline` scans with no caller, so it only writes the new hashes.
The barrier calls the baseline after it applies the queues, so the applied writes become the baseline, named to nobody.

## Functions

| Function | Result |
| --- | --- |
| `get_col_hash` | The row of last hashes for a table, beside its columns. |
| `hash_column` | The hash of the bytes of one column: its type's size for each row, and the bits of a toggle. |
| `scan_table` | Hashes each column of a table, stores a hash that changed, and tells the caller its type. |
| `storage_validate_scan` | Scans each live table and the cells out of the tables, and tells the caller each type whose bytes changed. |
| `storage_validate_baseline` | Stores the hash of each column and tells nobody, so the columns become the baseline. |
