# src/storage/storage_restore_head.c

This file checks the header of an image: `docs/intern/storage/storage_image.h.md`, *The header*.

## Functions

| Function | Result |
| --- | --- |
| `storage_check_head` | Checks the magic, the version, the kind `kind`, the count of the sections and the length. A delta has a longer header. Gives 0, or 1 after a refusal. |
