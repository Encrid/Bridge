# src/schema/schema_length.c

This file reads the length of an inline array, and gives the count reader that a list uses too.

## The length

The length is a number from 1. `schema_get_count` reads it with `strtoull` in base 0, so `0x10` is 16.
A token that does not begin with a digit is no number. Thus a name is refused, also a `constexpr` name, as the preprocessor does not replace it.

`strtoull` gives the largest number for one past 64 bits. This is past each limit, so the number is too long, and not a wrong word.
A number of 64 digits or more does not fit the token, so the reader cuts it. It counts it as too long too.

The array must keep offset + size + 8 <= `UINT32_MAX`, as `docs/intern/schema/schema_struct.c.md` tells.
So the reader refuses a length above (`UINT32_MAX` - 8 - offset) / the size of one item. The size of one item is never 0: `schema_check_type` refuses such a type.

Both refusals name the field. The first one tells what belongs there.
It adds the hint that a `constexpr` name is no macro only when the token is a name, not for `4u` or `(`.
The second one gives the length as the reader keeps it, and the limit of a struct: 4294967287 bytes.
A token of 64 characters or more is cut to its first 63 characters.

## Functions

| Function | Result |
| --- | --- |
| `schema_get_place` | Gives the offset of the next field: the size of the struct, rounded up to a multiple of `align`. It adds in 64 bits. |
| `schema_get_count` | Reads the token as an unsigned integer, and says whether it is too long: past 64 bits, or cut. Gives false for a token that does not begin with a digit, or that `strtoull` does not read whole. |
| `schema_refuse_count` | Refuses a token as no number from 1, as the `what` of `field`: `length` or `room`. Adds the `constexpr` hint for a name. Gives 1. |
| `close_length` | Reads the closing bracket of a length, and the word after it. Refuses another word with the name of the field. Gives 1 if refused. |
| `schema_read_length` | Reads the length of an inline array, from its opening bracket to past its closing one. Sets `count` and `array` of the field, and multiplies its size. Gives 1 if refused. |
