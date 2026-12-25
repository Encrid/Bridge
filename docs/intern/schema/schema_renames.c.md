# src/schema/schema_renames.c

This file reads the renames of a struct, after `was`.
What a rename may say is `docs/intern/schema/schema.h.md`, *The type set*.

## The reading

The renames follow the closing brace of the fields, so every field is known when they begin.
A brace opens them. Each rename is a field, then its old names, then `;`. A brace closes them.
The old names of a field are one block: each name ended by a zero, and one more zero after the last.
Each old name grows the block by one `realloc`, since a rename rarely lists more than one or two.

The reader refuses an old name that a field has now: that field keeps its own values, so the rename could never hold.
It also refuses an old name that another field already states, since one old value cannot fill two fields.

An old description of a relay can state renames too, and no relay needs them. `skip_renames` steps over them.
A save could hold thousands of them, and the checks above compare each one with all the others.

## Functions

| Function | Result |
| --- | --- |
| `add_old` | Adds the token to the old names of a field. Refuses a name that a field has now or that another field states. Gives 1 if refused. |
| `read_rename` | Reads one rename, from the field to its `;`. Gives 1 if refused. |
| `skip_renames` | Steps over the renames of an old description. Gives 1 if the text ends before their closing brace. |
| `schema_parse_was` | Reads the renames from their opening brace to the token after their closing brace. Gives 1 if refused. |
