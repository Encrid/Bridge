# src/storage/storage_sum.h

This header declares the sum of storage, for a test build only: `docs/intern/storage/storage_sum.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `storage_hold_sum` | Writes the sum of now to `sum`. True if `sum` was 0 or the same: the first call notes, and the next one compares. |
