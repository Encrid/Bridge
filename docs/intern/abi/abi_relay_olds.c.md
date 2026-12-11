# src/abi/abi_relay_olds.c

This file reads the old descriptions that a host hands to `bridge_relay` into declared types that the relay walks.
`docs/intern/abi/abi_relay_host.h.md` tells what each one holds.

## Two passes

`read_name` first checks each buffer and copies its name and its descriptor, so that each name is known.
Then `abi_read_old` parses each descriptor with the parser of a declaration: `docs/intern/schema/schema.h.md`.

A descriptor names a struct of a field by its bare name, in the namespace of its type.
`find_old` looks for that name among the descriptions first, and reads that one before it goes on.
A name with no description is the type of the world now, as `abi_find_type` finds it for a declaration.
So each struct of an old value has its old layout when the host gave it, and the layout of now when it did not.

## Checks

Each buffer must hold a description and the bytes its offsets name: a name with a namespace, and a kind.
A parsed descriptor must give the size and the alignment that its declaration states.
A struct that holds itself meets its own state while it is read, and is refused.

## Functions

| Function | Result |
| --- | --- |
| `read_name` | Reads one description by its size, checks it, and copies its name and its descriptor. |
| `find_old` | The type of a bare name: an old description, or the type of now. |
| `abi_read_old` | Parses one description, once. 1 with the reason when refused. |
| `abi_read_olds` | Reads each name, then parses each description. |
| `abi_free_olds` | Frees the names and the parsed layouts. |
