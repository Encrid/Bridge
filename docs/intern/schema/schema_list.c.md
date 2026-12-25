# src/schema/schema_list.c

This file reads a list field in a descriptor: `struct { bridge_items_t head; T items[N]; } name;`.
`BRIDGE_LIST` makes that text, so the reader takes no other form: `docs/extern/bridge_schema.h.md`, *The type set*.

## The layout

The field is the 16 bytes of its head, then `N` items. Its alignment is the larger of 4 and that of an item.
An item may be of each type of a field, except a string or a reference.
The name of the field comes after the form. So a refusal inside the form finds the name with `schema_peek_name`.
A declared struct can hold a string itself: `docs/intern/abi/abi_lists.c.md` refuses that later, as the reader sees no declared field.

## Functions

| Function | Result |
| --- | --- |
| `is_next` | Reads the next word, and tells if it is `word`. |
| `refuse_form` | Refuses the current word as no part of the form of a list. |
| `read_items` | Reads the head and the type of the items, up to `items [`. Checks the type of the items with `schema_check_type`. 1 with a refusal. |
| `read_room` | Reads `N`, 1 to 16777216, with `schema_get_count`, and the end of the form. Each refusal names the field. 1 with a refusal. |
| `schema_set_list` | Lays a list field out: its kind, its items and its room. It refuses a list of more than 2147483647 bytes, with the name of the field. 1 with a refusal. |
