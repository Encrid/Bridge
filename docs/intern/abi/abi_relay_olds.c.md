# src/abi/abi_relay_olds.c

This file reads the old descriptions that a host hands to `bridge_relay` into declared types that the relay walks.
`docs/intern/abi/abi_relay_host.h.md` tells what each one holds.

## Two passes

`read_name` first checks each buffer and copies its name and its descriptor, so that each name is known.
Then `abi_read_old` parses each descriptor with the parser of a declaration: `docs/intern/schema/schema.h.md`.

Each buffer must hold a description and the bytes its offsets name: a name with a namespace, and a kind.

## Functions

| Function | Result |
| --- | --- |
| `read_name` | Reads one description by its size, checks it, and copies its name and its descriptor. |
| `abi_read_olds` | Reads each name, then parses each description. |
| `abi_free_olds` | Frees the names and the parsed layouts. |
