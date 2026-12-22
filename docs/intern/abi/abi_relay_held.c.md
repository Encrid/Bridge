# src/abi/abi_relay_held.c

This file checks the enum or bitmask type of a field, when a relay carries the field.

## The rule

An old description of the type gives its old width and constants. They must hold now: `abi_check_constants`.
`bridge_relay` with no old description of the type cannot vouch for them, so it refuses the value.
A reload has no old bytes, and its own relay of the type checked it, so it refuses nothing here.

## Constants

| Constant | Value |
| --- | --- |
| `DESCRIBED` | True. The test build `bridge-cut` sets `BRIDGE_CUT_UNDESCRIBED`, which makes it false: a relay then carries such a field with no old description of its type. |

## Functions

| Function | Result |
| --- | --- |
| `abi_check_held` | Checks the type of an enum or bitmask field, and names the field and the type in a refusal. 1 with a refusal. |
