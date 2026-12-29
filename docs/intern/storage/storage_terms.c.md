# src/storage/storage_terms.c

This file takes the terms of a system or of an observer at a load, and forgets them at an unload.

## A record of terms

Storage has `[budget] systems` records, for the systems and the observers together.
The module that registers counted first, so a free record exists.
A record has its own part of each list: `[budget] terms` terms, and a `list` and a `pos` of `table_room` plus 2 places each.
The bytes of the 2 fit in 32 bits. The shared block has 8 bytes for each table id too, and it is at most 4 GiB: `docs/intern/block/block_layout.c.md`, *The limits*.

A new system gets each live table that it reads, and its load or its reload then writes all spans again.
A system that comes back after a refused reload gets them too: `docs/intern/abi/abi_alloc.c.md` tells what else comes back.
A forgotten system gives its place in `systems` to the last system.
A forgotten observer gives its place to the observers after it, in their order, since storage tells the observers in the order they came.

## Functions

| Function | Result |
| --- | --- |
| `take_terms` | Takes a free record of terms for a system or an observer, with its own part of each list, and copies the terms into it. |
| `copy_terms` | Copies the type and the operator of each term. Notes `picks` when a term is of `STORAGE_PROBED`, and `follows` when one is a target term. |
| `storage_add_system` | Takes the terms of a system, and lists each live table that it reads. It counts the tables that hold a row. |
| `storage_add_observer` | Takes the terms of an observer, and who gets what it is owed. A message observer joins the hearers of its type. |
| `storage_forget` | Forgets the terms of a system or of an observer, and frees its record. A message observer leaves the hearers of its type. |
