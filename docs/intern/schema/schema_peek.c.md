# src/schema/schema_peek.c

This file checks the type of a field, and finds the name of the field for a refusal.

## The name of a field

In a descriptor, the name of a field comes after its type, and after the whole form of a list.
So a refusal at the type, or at the room of a list, reads ahead for the name.
`schema_peek_name` reads on a copy of the reader, so the reader itself does not move.
It first reads the words of `form`, where `*` is any word. If a word differs, or the word after them is no name, it gives `?`.

## The type of a field

A type must have a size from 1, and its alignment must be 1, 2, 4 or 8. Its size must be a multiple of its alignment.
The struct keeps 8 bytes for the padding at its end: `docs/intern/schema/schema_struct.c.md`, *Limits*. An alignment above 8 would break that.
Near `UINT32_MAX`, the padding of a wider alignment would pass those 8 bytes, and the size would wrap.

## Functions

| Function | Result |
| --- | --- |
| `schema_peek_name` | Reads the words of `form` and 1 more on a copy of the reader. Writes that last word into `name`, or `?` if `form` does not match or the word is no name. |
| `say_fault` | Writes the fault of a type into `text`, as *The type of a field* tells, and tells if there is one. |
| `schema_refuse_field` | Puts `field` into `what` in place of `%s` first, then writes it as `schema_refuse` does. So `what` writes `%%s` where the token goes. Gives 1. |
| `schema_check_type` | Refuses the type of the field after `form` with the fault of `say_fault`. The refusal names the type and the field. Gives 1 if refused. |
