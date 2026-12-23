# src/storage/storage_named.h

This header makes a table the one that its set finds.

## The hash of tables

The hash has `hash_room` places, a power of two, and a place holds a table id or 0 for none.
A table goes in the first empty place from where `hash_set` points, a place at a time.
When a table leaves, each table after it, up to the next empty place, goes into the hash again.
So a search that stops at an empty place never misses a table.

## Functions

| Function | Result |
| --- | --- |
| `name_table` | Makes table `t` the table that its set finds. |
| `move_home` | Takes out the table at place `k` of the hash, and puts it where a search finds it. A place before it is now empty. |
| `unname_table` | Makes table `t` no longer the table that its set finds. |
