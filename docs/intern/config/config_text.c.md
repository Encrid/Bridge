# src/config/config_text.c

This file writes a setting into a field that holds text, and refuses a setting for a field that no setting fills.

## Where a text goes

The type of the field says where a text goes, and the author chooses it when the author declares the field:

| Field | Where the text goes |
| --- | --- |
| `char name[N]` | The bytes, inline in the value, and a zero after them. Text that does not fit is refused. |
| `bridge_text_t` | The bytes in a heap block that the settings own, with their length. |
| An enum | The constant of that name: `docs/intern/config/config_enum.c.md`. |

Bounded text goes in the column, and text with no bound goes in the heap.
A text that lives for less than a phase goes in the scratch arena, and no setting goes there.

## A bridge_text_t

The bytes of the text go after the row, after the texts written before it: `docs/intern/config/config_room.c.md`, *The texts after the row*.
Each text takes the room that `docs/intern/config/config_room.c.md`, *The room*, gives.
No zero ends the text: its length tells where it ends.
The field gets the distance of the bytes from the start of the row, and their length. Its room stays 0.
`storage_give_single` moves the bytes to the heap when no setting was refused.

A setting that is not text is refused as a misfit.

## A char array

The bytes go inline, and the zero after them comes from the value, which starts as zeros.
A text that does not fit with its zero is refused, with its length and the length of the field.
A setting that is not text is refused as a misfit. An array that is not of `char` takes only a list: `docs/intern/config/config_list.c.md`.

## A struct

No setting fills a field that is a struct, so any setting for one is refused as a misfit.

## Functions

| Function | Result |
| --- | --- |
| `get_text_len` | Gives the length of a text setting, or 0 for a setting that is not text. |
| `put_text` | Copies the bytes of a text setting after the row. Gives their distance from the start of the row. |
| `config_seed_text` | Writes a text into a `bridge_text_t` in the queued form: where its bytes are after the row, and how many. Gives 1 if it refuses. |
| `config_seed_struct` | Refuses a setting for a field that is a struct. Gives 1. |
| `config_seed_array` | Writes a text into a char array: the bytes, inline, and a zero after them. Gives 1 if it refuses. |
