# src/storage/storage_since.h

This file compares the ticks of the stamps, and tells how old a stamp can get: `docs/intern/storage/storage_age.c.md`.
The compare works across the wrap of 32 bits, since no stamp is older than `STAMP_AGE` and `AGE_STEP` together.

## Functions

| Function | Result |
| --- | --- |
| `get_old_stamp` | The stamp of what never changed: `STAMP_AGE` ticks before the last multiple of `AGE_STEP`. So 2 equal worlds give equal stamps, whenever each one made its tables. |
| `is_since` | Whether a stamp is not before a tick: their difference, as a signed 32-bit number, is 0 or more. |
