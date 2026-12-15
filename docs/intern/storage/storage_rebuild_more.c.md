# src/storage/storage_rebuild_more.c

This file builds the shown parts of storage after an apply, for `docs/intern/storage/storage_rebuild.c.md`.

## What it builds

The shown index tells a module each entry as a module sees it. A dead or held entry shows no table.
The shown bits of each direct type copy its given bits.
Each system gets the place of each table that it matches, and its count of filled tables.
The directory tells the rows and the block of each table.

## Functions

| Function | Result |
| --- | --- |
| `storage_rebuild_index` | Builds the shown index and the shown bits of the direct types. |
| `storage_rebuild_terms` | Builds the places of the matched tables of each system. |
| `storage_rebuild_directory` | Builds the directory and the filled flag of each table. |
