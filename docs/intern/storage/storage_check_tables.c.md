# src/storage/storage_check_tables.c

This file checks the tables and the matched lists, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

The tables that are no table of a sparse set are at most `[budget] tables`. A sparse set then always finds a free id for its own table: `docs/intern/storage/storage_make.h.md`.

The free tables form one list, and the kept tables form one list with links both ways.
The walk of the free list stops after the count of free tables, so a loop in it ends.
The walk of the keep list needs no such stop: each table points back to the one before it, so a loop breaks that rule.
No two named tables hold one set.
Each system lists each live table that its terms read, once, and no other table.

## Functions

| Function | Result |
| --- | --- |
| `is_free_fit` | Tells if the free list holds each table that is not live once. |
| `is_keep_fit` | Tells if the keep list holds each kept table once, in both directions. |
| `is_list_fit` | Tells if a system lists the tables that it matches. |
| `is_named_fit` | Tells if each named table is the one that its set finds, and checks each system. |
| `storage_check_tables` | Runs the checks of the tables. |
