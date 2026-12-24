# src/abi/abi_relay_held.c

This file checks the enum or bitmask type of a field, when a relay carries the field.

## The rule

An old description of the type gives its old integer and constants. They must hold now: `abi_check_constants`.
`bridge_relay` with no old description of the type cannot vouch for them, so it refuses the value.
A reload has no old bytes, and its own relay of the type checked it, so it refuses nothing here.

## The sign of an integer

An integer of the same width and the other sign has the same bytes.
But a kept value past the top of the signed one reads as a negative number, so `abi_check_integer` refuses it too.

## Functions

| Function | Result |
| --- | --- |
| `abi_check_integer` | Compares the width and the sign of the integers of 2 descriptions. 1 with a refusal. |
| `abi_check_held` | Checks the type of an enum or bitmask field, and names the field and the type in a refusal. 1 with a refusal. |
