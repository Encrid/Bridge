# src/abi/abi_value.c

This file finds the value of an attach, after it checks the value.
`docs/extern/bridge_abi.h.md`, *attach and detach*, tells what a module hands.

## The checks

- A tag has no value, and an attach of a tag that hands a value is refused.
- `BRIDGE_ZEROED` gives the zero value of the type.
- Any other value is the offset of the value in the scratch arena. A value that does not lie in it is refused.

## Functions

| Function | Result |
| --- | --- |
| `abi_read_value` | Where the value of an attach is, or `nullptr` after a refusal. |
