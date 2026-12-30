# src/storage/storage_plan.c

This file makes the copies of a plan and drops them: `docs/intern/storage/storage_plan.h.md`.

`list_parts` names each array once, so the size and the copy cannot differ.
`sets` comes first, as its words need 8 bytes of alignment.

## Functions

| Function | Result |
| --- | --- |
| `list_parts` | Gives the place of the pointer and the length of each array. |
| `storage_size_plan` | Adds the lengths. |
| `storage_open_plan` | Keeps the fields, copies each array, and turns off what a plan must not write. |
| `storage_close_plan` | Puts the fields back. |
