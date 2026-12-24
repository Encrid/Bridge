# src/storage/storage_single.c

This file gives a singleton its value outside a barrier, for the settings of a module: `docs/intern/config/config.c.md`.

## The value

Index 0 comes to carry the singleton, and storage tells the observers after it wrote the value.
It tells them that only this singleton is attached, so an observer of another singleton hears no `BRIDGE_ON_ATTACH`.
The value comes in the queued form, and its lists go to the heap, owned by the singleton: `docs/intern/storage/storage_list_put.c.md`.

The references of the value enter the index at once: `docs/intern/storage/storage_ref_mend.c.md`, *The value of a singleton*.
A singleton that was not set adds its fields to `ref_used`. When `[budget] references` has no room for them, nothing is written.

## The kept value

The singleton can hold a value already: that of a module that went, while another module holds the type.
`single_kept_t` keeps the row, the cells of the lists and the state until each new list has its block. The caller gives the memory.

When each list has its block, the blocks of the old lists are marked, and the next barrier frees them.
When a list finds no block, the new blocks go free at once, and the row, the cells and the state come back.
So a refused load leaves the kept value as it was, and each block of the heap that is in use.
The counts of the edits and of the most bytes in use can be higher after it, and each module gets its layout again.

## Functions

| Function | Result |
| --- | --- |
| `end_kept` | Marks the blocks of the lists of the old value. |
| `put_back` | Frees the new blocks, and puts the old value back. |
| `keep` | Copies the row, the cells and the state of the singleton. |
| `tell_given` | Tells the observers that index 0 carries the singleton. |
| `storage_give_single` | Gives a singleton its value, and tells its observers. Gives `STORAGE_NO_REFS` when the references have no room, and `STORAGE_NO_HEAP` when a list finds no block. The singleton then keeps its value. |
