# src/module/module_free_type.c

This file frees the record of a declared type: `docs/intern/module/module_types.c.md`.
A declaration that fails half way frees its record here too, so each part can be null.

## Functions

| Function | Result |
| --- | --- |
| `module_free_type` | Frees a declared type with what it holds: its layout, runs, types, name, zero value and descriptor. Null is nothing. |
