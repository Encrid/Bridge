# src/abi/abi_relay_value.c

This file carries one old value to the layout of its type now, for `bridge_relay`.
`docs/intern/abi/abi_relay_fields.c.md` holds the rules: this file runs them on one value and applies the runs.

## The value

`check_value` finds the type of now by the name of the first description, and checks the value and the room.
An enum, a bitmask and a tag go through `abi_relay`, which refuses another kind and a constant that changed. Their bytes copy as they are.
A struct goes through `abi_relay_fields` with one row, which gives the runs of bytes that keep their value.
It also gets the old bytes, since the head of each list field tells how many items to carry.
`apply_runs` zeroes the new value, then copies each run, so a new field gets zeros.

The losses are the text that `abi_say_lost` builds. The stand-in module states no loss it accepts, so each loss shows.
`give_lost` copies the text only when the room holds it with its zero.

## Functions

| Function | Result |
| --- | --- |
| `check_value` | 0 when the type exists and the value and the room fit; else 1 with the reason. |
| `apply_runs` | Writes the new value from the old one. |
| `give_lost` | Copies the text of the losses, and gives its length. |
| `relay_struct` | Works out the runs of a struct and applies them. |
| `abi_relay_value` | Carries the value, and gives the length of the losses, or -1. |
