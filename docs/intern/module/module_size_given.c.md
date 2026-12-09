# src/module/module_size_given.c

This file counts the bytes that the settings of a config take in the scratch arena.

## The bytes

| Part | Bytes |
| --- | --- |
| A `bridge_given_t` for each setting | 24 |
| A `bridge_given_value_t` for each item of each list | 8 |
| Each key, each text, and each text of an item | Its length, with no zero |

The sum is rounded up to a multiple of 8, as `scratch_used` is: `docs/extern/bridge_abi.h.md`, *The settings*.
The sum is counted in 64 bits, so no count of settings or of items wraps it.
The check that it fits, and the write, both use it: `docs/intern/module/module_check_given.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `size_texts` | Gives the bytes of the texts of one setting: its key, its text, and the texts of its items. |
| `module_count_items` | Gives how many items the lists of a config hold. |
| `module_size_settings` | Gives the bytes that the settings of a config take in the scratch arena. |
