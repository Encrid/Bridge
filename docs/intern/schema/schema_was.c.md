# src/schema/schema_was.c

This file finds a field by its name, and answers whether a field had a name before.
`docs/intern/schema/schema_renames.c.md` tells how the old names of a field lie in `was`.

## Functions

| Function | Result |
| --- | --- |
| `schema_was` | Whether `name` is among the old names of a field. |
| `schema_field_named` | The field of a name in a struct, or nullptr. |
