# src/config/config_room.c

This file counts the bytes of text that the settings of a module take, before any of it is written.

## The room

Only a text for a `bridge_text_t` field takes room after the row.
So does a list of texts for an array of `bridge_text_t` of its count.
Each such text takes its length rounded up to 8 bytes.
A text for a char array, and any other setting, takes no room there. A list that the field refuses takes none either, since the load stops.

## The texts after the row

The row of the settings is allocated with the room of the texts after it: `docs/intern/config/config.c.md`.
The texts start at the size of the value rounded up to 8, in the queued form of `docs/extern/bridge_abi.h.md`, *queued*.
So no byte of the heap changes before each setting passes.
`storage_give_single` then places each text into a heap block that the singleton owns: `docs/intern/storage/storage_list_put.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `get_text_size` | Gives how many bytes one setting takes after the row. A text for a `bridge_text_t` field takes its length rounded up to 8. A list takes what `config_size_list_text` gives. |
| `count_text` | Gives how many bytes all the settings take after the row. |
| `config_place_text` | Writes the bytes of text of all the settings into `text_room`. |
