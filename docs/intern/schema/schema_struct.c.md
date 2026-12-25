# src/schema/schema_struct.c

This file reads a struct from its descriptor, a field at a time, and lays it out as C lays it out.
The layout rule is `docs/extern/bridge_schema.h.md`, *The type set*.

## A field

A field is a type, a name, a length in brackets for an inline array, and a semicolon.
The length is an integer from 1: `docs/intern/schema/schema_length.c.md`.
A list field takes no length: its room is in its own form.

## Limits

Each field keeps offset + size + 8 <= `UINT32_MAX`, where `offset` is where the field begins. The sum is in 64 bits, so it does not wrap.
No type has an alignment above 8: `schema_check_type` refuses one. So the 8 keeps room for the padding at the end of the struct.
Thus a struct holds at most 4294967287 bytes, and each refusal of its size gives that limit.

`close_struct` checks it again after the padding at the end, in 64 bits. A field can end at 4294967287, and the padding then passes the limit.

Before the first field, the reader takes the room of the fields once: one field for each `;` of the text, and one more.
A field is added before its `;` is read, so the one more holds a last field with no `;`. Thus the array never grows, and no number sizes it.
If there is no memory for the array, the reader refuses the descriptor at its brace. With no memory for a copy of a name, it refuses it at that name.

The reader does not refuse two fields of one name.

## Functions

| Function | Result |
| --- | --- |
| `add_field` | Adds a field that the token names, in the room of the fields. Gives 1 when its name cannot be copied for want of memory. |
| `place_field` | Places the field just added at the offset of `schema_get_place`, and counts it in the size and the alignment of the struct. It keeps offset + size + 8 <= `UINT32_MAX`, and refuses a field past it with its name. Gives 1 if refused. |
| `read_field` | Reads one field, from its type to its semicolon, and lays it out. Checks its type with `schema_check_type`. Records the size of one item before an array multiplies it. Refuses a length after a list. Gives 1 if refused. |
| `close_struct` | Refuses a struct with no field. Rounds the size up to a multiple of the widest field, and refuses a size past 4294967287. Gives 1 if refused. |
| `schema_parse_struct` | Takes the room of the fields, and reads them to the closing brace. Then it calls `close_struct`. Gives 1 if refused. |
