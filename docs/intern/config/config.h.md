# src/config/config.h

This header gives the settings of a module: one value of the component that its author named, written after `init` by what each field is.
`docs/intern/config/config.c.md`, *The settings component*, tells what the settings are.

## The text of the settings

Bridge writes the settings text of a module after `init`, into heap blocks that the settings singleton owns.
The texts follow the row in the queued form, and `storage_give_single` places them: `docs/intern/storage/storage_list_put.c.md`.
`docs/intern/config/config_room.c.md` counts the text before any setting is written.
A block goes when its row goes, so no share of a module holds a text.

## Types

| Type | Content |
| --- | --- |
| `config_seed_t` | The settings of a module while they are written. |
| `config_seeder_fn_t` | A function that writes one setting into a field of one kind. It gives 1 if it refuses the setting. |
| `config_integer_t` | The integers that a field of an integer kind holds: `least` to `most`, and `size`, its length in bytes. |

The fields of `config_seed_t`:

| Field | Content |
| --- | --- |
| `w`, `m`, `cfg` | The world, the module, and the config of the module. |
| `c` | The component that the settings are a value of. |
| `row` | That value, while it is written. The texts follow it, at the next multiple of 8: `docs/intern/config/config_room.c.md`, *The texts after the row*. |
| `text_used` | How many bytes of text the settings before this one wrote after the row. |
| `text_room` | How many bytes of text all the settings take after the row. |
| `why`, `why_len` | Where the reason of a refusal goes, and its length. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `config_seed` | `src/config/config.c` | Checks the settings, and writes them: `docs/intern/config/config.c.md`, *Functions*. `err` says which setting or name was refused. |
| `config_refuse` | `src/config/config_say.c` | Says why the settings are refused: `docs/intern/config/config_say.c.md`, *Functions*. |
| `config_say_misfit` | `src/config/config_say.c` | Refuses a setting of the wrong kind: `docs/intern/config/config_say.c.md`, *Functions*. |
| `config_say_short` | `src/config/config_say.c` | Refuses settings that the budget has no room for: `docs/intern/config/config_say.c.md`, *Functions*. |
| `config_place_text` | `src/config/config_room.c` | Counts the room of the settings text: `docs/intern/config/config_room.c.md`, *Functions*. |
| `config_seed_setting` | `src/config/config_field.c` | Writes one setting: `docs/intern/config/config_field.c.md`, *Functions*. |
| `config_find_field` | `src/config/config_field.c` | Finds the field of a key: `docs/intern/config/config_field.c.md`, *Functions*. |
| `config_seed_field` | `src/config/config_field.c` | Writes a setting into a field: `docs/intern/config/config_field.c.md`, *Functions*. |
| `config_seed_list` | `src/config/config_list.c` | Writes a list into an array: `docs/intern/config/config_list.c.md`, *Functions*. |
| `config_size_list_text` | `src/config/config_list.c` | Gives the room of the texts of a list: `docs/intern/config/config_list.c.md`, *Functions*. |
| `config_seed_bool` | `src/config/config_scalar.c` | Writes a bool field: `docs/intern/config/config_scalar.c.md`, *Functions*. |
| `config_seed_float` | `src/config/config_scalar.c` | Writes a float field: `docs/intern/config/config_scalar.c.md`, *Functions*. |
| `config_seed_integer` | `src/config/config_scalar.c` | Writes an integer field: `docs/intern/config/config_scalar.c.md`, *Functions*. |
| `config_seed_enum` | `src/config/config_enum.c` | Writes an enum field: `docs/intern/config/config_enum.c.md`, *Functions*. |
| `config_seed_bitmask` | `src/config/config_bitmask.c` | Writes a bitmask field: `docs/intern/config/config_bitmask.c.md`, *Functions*. |
| `config_seed_text` | `src/config/config_text.c` | Writes a `bridge_text_t` field: `docs/intern/config/config_text.c.md`, *Functions*. |
| `config_seed_struct` | `src/config/config_text.c` | Refuses a struct field: `docs/intern/config/config_text.c.md`, *Functions*. |
| `config_seed_array` | `src/config/config_text.c` | Writes an inline array: `docs/intern/config/config_text.c.md`, *Functions*. |

Each seeder gives 1 if it refuses the setting.
There is one seeder for each kind of field, and one for an inline array.
