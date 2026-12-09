# src/module/module_check_given.c

This file checks the settings of a config before the module exists.

## Why before the module

A start copies the settings before the first call: `docs/intern/module/module_given.c.md`.
Thus each setting must be good before then. A refusal at the check costs no image and no instance, and stops nothing.
The checks are those of a setting alone. A check against the config component waits for `init`: `docs/intern/config/config.c.md`.

## The checks

In this order, for each setting, and the first refusal stops:

1. A key.
2. A kind from `BRIDGE_BOOL` to `BRIDGE_LIST`.
3. For text, a text that is not null.
4. A key that no setting before it has.
5. For a list, a `bridge_setting_list_t` that is not null.
6. For a list, a kind of item from `BRIDGE_BOOL` to `BRIDGE_STRING`, or 0 with no item.
7. For a list with items, items that are not null, and for a list of text, no null text.

A config that states settings and gives no array of them is refused first.
Then the bytes of the list must fit in the scratch arena: `docs/intern/module/module_size_given.c.md`.
The texts of the refusals are in `docs/extern/bridge.h.md`, *A module refused*.

## Functions

| Function | Result |
| --- | --- |
| `check_list` | Refuses a list that is null, of no kind of item, with items that are null, or with a text that is null. Gives 1 with a record. |
| `is_repeated` | Gives whether setting `i` has the key of a setting before it. |
| `check_one` | Makes the checks of one setting. Gives 1 with a record. |
| `module_check_settings` | Checks the settings of a config, and that they fit in the scratch arena. Gives 1 with a record. |
