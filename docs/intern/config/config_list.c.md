# src/config/config_list.c

This file writes a setting of the kind `BRIDGE_LIST` into an array of the config component.

## The shape

A list fills an array of the same count, and nothing else:

- A field that is no array refuses a list, as a misfit.
- An array of `char` refuses a list, as a misfit: it holds one text.
- An array of another count refuses the list, with both counts.

The count must match, since an array has no count of its own: `docs/decisions/settings_at_init.md`, *A list in the config component*.

## The items

Each item fills one item of the array as a setting alone fills a field of that type.
Thus a list reuses each seeder, with its checks of range, of enum and of bitmask: `docs/intern/config/config_field.c.md`.
The item `i` sits at the offset of the field, plus `i` times the size of one item, `size` of `schema_field_t`.
A refusal of an item names the key of the list.

## Functions

| Function | Result |
| --- | --- |
| `seed_item` | Writes item `i` of a list into item `i` of the array, as a setting of the kind of the items. Gives 1 if it refuses. |
| `config_seed_list` | Writes a list into an array of its count. Gives 1 if it refuses. |
| `config_size_list_text` | Gives the room that the texts of a list take in the persistent arena: each text rounded up to 8. 0 for a list of no text, or one that the field refuses. |
