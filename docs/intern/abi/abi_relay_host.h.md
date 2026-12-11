# src/abi/abi_relay_host.h

This header holds what a relay for the host shares: the old descriptions as Bridge reads them, and the checks of a buffer.
`docs/intern/bridge/bridge_relay.c.md` tells who calls it.

## Types

| Type | Content |
| --- | --- |
| `relay_olds_t` | The stand-in module, the buffers of the host, and one declared type and one state for each description. |
| `relay_finding_t` | What a lookup of a name in a descriptor needs: the descriptions, and the type whose descriptor it reads. |

A state is 0 before Bridge reads a description, 1 while it reads it, and 2 once read.
So a description that holds itself, at any depth, meets its own state of 1.

## Functions

| Function | Result |
| --- | --- |
| `abi_fits_in` | Whether a range of bytes lies in a buffer. |
| `abi_read_sized` | Copies a description by the size it states, with 0 in each field past it. Refuses a size above the one of now, or below `DESCRIBED_LEAST`. |
| `abi_is_described` | Whether a declaration names, kinds and ranges as `bridge_describe` writes them. |
| `abi_read_old` | Reads one description into its declared type. |
| `abi_read_olds` | Reads each description, or refuses at the first that fails. |
| `abi_free_olds` | Frees what the reads took. |
| `abi_relay_value` | Carries the value to the layout of now, and gives how long the text of the losses is. |
