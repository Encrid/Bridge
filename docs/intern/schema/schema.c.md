# src/schema/schema.c

This file gives `schema_parse`, `schema_given_name` and `schema_free`: a type read whole from its text, or refused whole.
What a descriptor may say is `docs/intern/schema/schema.h.md`, *The type set*.

## The steps

1. `schema_parse` empties `out`, and starts a reader at the first character of the text.
2. It sets the last value to -1, below zero, so that the first counted constant is 0.
3. It reads the first token.
4. `parse_body` reads the body that the kind of the source names, and the token after it.
5. For a struct, a `was` there begins its renames, which `schema_parse_was` reads.
6. `check_end` refuses a text that goes on after that.
7. After a refusal, `schema_free` frees what the reading made.

For a kind other than `BRIDGE_STRUCT`, `parse_body` reads constants: those of a bitmask for `BRIDGE_BITMASK`, and those of an enum for any other kind.
For a struct, the text must begin with a brace.

## Functions

| Function | Result |
| --- | --- |
| `parse_body` | Reads constants with `schema_parse_constants`, or a struct with `schema_parse_struct` after its opening brace and its renames after `was`. Then reads the next token. Gives 1 if refused. |
| `check_end` | Refuses the token after the body, if the text has one. Gives 1 if refused. |
| `schema_parse` | Lays out a type from its text. Gives 0 and fills `out`, or gives 1 and writes `why` of the source, with nothing left allocated. |
| `schema_given_name` | The name of the given type of a kind, as `SCHEMA_GIVEN` holds it. The kind must be one it holds. `describe` names the given items of a list with it. |
| `schema_free` | Frees the name and the old names of each field, the name of each constant, and both arrays. Leaves the type empty. |
