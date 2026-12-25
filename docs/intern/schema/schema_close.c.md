# src/schema/schema_close.c

This file ends the reading of a type: the size of a struct, then the names of the fields or of the constants.

`schema_close_struct` checks the size again after the padding at the end, in 64 bits: `docs/intern/schema/schema_struct.c.md`, *Limits*.

A C compiler refuses two fields or two constants of one name. So such a descriptor is not one of `BRIDGE_SCHEMA_TEXT`, and the reader refuses it.
A relay then meets each field of now once at most, for any old description: `docs/intern/abi/abi_relay_fields.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `check_order` | Sorts the names, and refuses the first one that is there twice. |
| `schema_check_names` | Takes room for the names, and calls `check_order`. Gives 1 if refused. |
| `schema_close_struct` | Refuses a struct with no field. Rounds the size up to a multiple of the widest field, and refuses a size past 4294967287. Then it checks the names. Gives 1 if refused. |
