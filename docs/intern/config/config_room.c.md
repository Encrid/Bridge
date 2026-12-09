# src/config/config_room.c

This file finds where the text of the settings of a module goes, before any of it is written.

## The room

Only a text for a `bridge_text_t` field takes room in the persistent arena.
So does a list of texts for an array of `bridge_text_t` of its count.
Each such text takes its length rounded up to 8 bytes.
A text for a char array, and any other setting, takes no room there. A list that the field refuses takes none either, since the load stops.

## Where the text goes

1. Add up the room of every setting. If it is 0, nothing more is needed.
2. If the module had a block of text at its last load, and the text fits there, use that block.
3. If not, take the room from the start of what is left of the persistent share of the module.

If the share has not the room, or the module has no share, the load is refused.
The refusal gives the bytes of text, and the bytes left in the share.

## The private copy

The settings write their texts into a private copy of the block, which follows the value in its allocation: `docs/intern/config/config.c.md`.
So no byte of the block changes before each setting passes.
`config_keep_text` copies the texts into the block when no setting was refused.
A refusal frees the copy with the value, and the block keeps its old text.

## Functions

| Function | Result |
| --- | --- |
| `get_text_size` | Gives how many bytes of the arena one setting takes. A text for a `bridge_text_t` field takes its length rounded up to 8. A list takes what `config_size_list_text` gives. |
| `count_text` | Gives how many bytes of the arena all the settings take. |
| `reuse_kept` | Takes the block that the text of the module had at its last load, if `total` bytes still fit there. |
| `config_place_text` | Finds where the text of the settings goes, before any is written: the block it had, or the persistent share of the module. Gives 1 if there is no room. |
| `config_keep_text` | Copies the texts that the settings wrote into the private copy, into their block. |
