# src/schema/schema_length.c

This file reads the length of an inline array, and places a field in a struct.

## The length

The length is a number from 1. `get_count` reads it with `strtoull` in base 0, so `0x10` is 16.
A token that does not begin with a digit is no number. Thus a name is refused, also a `constexpr` name, as the preprocessor does not replace it.
A number past 64 bits sets `ERANGE`, and the reader counts it as too long, not as a wrong word.

The array must keep offset + size + 8 <= `UINT32_MAX`, as `docs/intern/schema/schema_struct.c.md` tells.
So the reader refuses a length above (`UINT32_MAX` - 8 - offset) / the size of one item. The size of one item is never 0: `schema_set_type` refuses such a type.

Both refusals name the field. The first one tells what belongs there; the second one gives the length as written.

## Functions

| Function | Result |
| --- | --- |
| `schema_get_place` | Gives the offset of the next field: the size of the struct, rounded up to a multiple of `align`. It adds in 64 bits. |
| `schema_refuse_field` | Puts `field` into `what` in place of `%s` first, then writes it as `schema_refuse` does. So `what` writes `%%s` where the token goes. Gives 1. |
| `get_count` | Reads the token as an unsigned integer, and says whether it is past 64 bits. Gives false for a token that was cut, that does not begin with a digit, or that `strtoull` does not read whole. |
| `refuse_length` | Refuses the length of a field: as too long when `long_one` is true, else as no number from 1. Gives 1. |
| `schema_read_length` | Reads the length of an inline array, from its opening bracket to past its closing one. Sets `count` and `array` of the field, and multiplies its size. Gives 1 if refused. |
