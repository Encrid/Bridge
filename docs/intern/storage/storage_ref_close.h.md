# src/storage/storage_ref_close.h

This header declares the steps around the doom of a barrier: `docs/intern/storage/storage_ref_close.c.md`, `docs/intern/storage/storage_ref_left.c.md` and `docs/intern/storage/storage_ref_again.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `is_gone` | True when the fold destroyed the entity at `index`. |
| `is_living` | True when the holder lives, or is 0, which holds the singletons. |
| `is_settled` | True when the entry is free, or its target lives. |
