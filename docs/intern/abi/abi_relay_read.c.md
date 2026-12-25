# src/abi/abi_relay_read.c

This file parses one old description of a relay, and before it each description that it holds.

A descriptor names a struct of a field by its bare name, in the namespace of its type.
`find_old` looks for that name among the descriptions first, with `docs/intern/abi/abi_relay_names.c.md`, and reads that one before it goes on.
A name with no description is the type of the world now, as `abi_find_type` finds it for a declaration.
So each struct of an old value has its old layout when the host gave it, and the layout of now when it did not.

## Checks

A parsed descriptor must give the size and the alignment that its declaration states.
A struct that holds itself meets its own state while it is read, and is refused.

A description can hold another one, and that one the next, so the read calls itself.
A crafted set can make that as deep as it has items. So the read stops at `RELAY_LEVELS`, before the stack ends.
The host gives them in any order, and the read of an outer one can find the inner ones read.
So the state of each one keeps how deep it is, and `check_levels` refuses the same descriptions in each order.

## Functions

| Function | Result |
| --- | --- |
| `find_old` | The type of a bare name: an old description, or the type of now. |
| `check_levels` | Refuses more levels than `RELAY_LEVELS`. |
| `parse_old` | Parses one description, and checks its size, its alignment and its depth. |
| `abi_read_old` | Reads one description, once. 1 with the reason when refused. |
