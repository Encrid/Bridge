# src/storage/storage_access.c

This file writes the rows of access of a module: for each system and observer, what it reads and writes in place.
`docs/extern/bridge_abi.h.md`, *Access*, tells what a backend checks with them.

## The rows

The rows follow `owned` in the private memory: `docs/intern/storage/storage_publish.h.md`.
The systems come first, by slot, and then the observers, by slot. Each row has a byte for each declared type.

A term names a declared type. Its byte is `BRIDGE_WRITE` for a term that writes, and `BRIDGE_READ` for a term that reads.
Two terms of one type keep the higher of the two. A term of `BRIDGE_NOT` touches nothing, so its type keeps 0.

The terms and the declarations change only at a load, a reload, an unload or a declaration.
Each of these sets `layout_moved`, so storage writes the rows only at a publish of the whole module.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | The slot of a declared type in the module. A term names only a type that its module declared. |
| `write_row` | Writes the row of one system or observer from its terms. |
| `storage_publish_access` | Writes the rows of each system and observer of the module, at a publish of the whole module. |
