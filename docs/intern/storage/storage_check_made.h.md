# src/storage/storage_check_made.h

This header declares the check of the ids that the queued clones make, and the marks of a row that it shares: `docs/intern/storage/storage_check_made.c.md`.

| Name | Meaning |
| --- | --- |
| `BLOCKED` | The row of an id in a spawn block, during the check. |
| `MADE` | The row of an id that a queued clone makes, during the check. |
