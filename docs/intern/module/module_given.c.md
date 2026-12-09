# src/module/module_given.c

This file writes the settings of a config into the scratch arena of a new instance, before its first call.

## The write

A start writes the list after it makes the instance, and before `init` or `reload`: `docs/intern/module/module_start.c.md`.
The check of the config found that the bytes fit: `docs/intern/module/module_check_given.c.md`.

1. Lay the entries at the start of the scratch arena, one `bridge_given_t` for each setting.
2. Lay the items of the lists after the entries, in the order of the settings.
3. Lay the texts after the items, setting by setting: the key, then the text or the texts of the items.
4. Write `settings` and `setting_count` in the header. `settings` is 0 when there is no setting.
5. Set `scratch_used` to the end of the texts, rounded up to 8.

The order is the one that `docs/extern/bridge_abi.h.md`, *The settings*, states.
A bool is 0 or 1 in 8 bytes, so no byte of the list is left undefined.
The first barrier clears the list: `docs/intern/block/block_log.c.md`, *The drain*.

## Functions

| Function | Result |
| --- | --- |
| `put_text` | Copies a text after the texts before it, with no zero. Gives where it is, and its length. |
| `give_value` | Gives the `bridge_given_value_t` of one value of a kind. |
| `give_list` | Writes the items of a list, and its entry. |
| `give_one` | Gives the entry of one setting, and writes its key and its value. |
| `module_give_settings` | Writes the list of the settings, and its fields of the header. |
