# src/bridge/bridge_system_after.c

This file tells the host which systems one system runs after: `bridge_system_after`.
`docs/extern/bridge.h.md`, *bridge_system_after*, tells what a host gets.

## The slots

A system keeps the slots that its `before` named, as bits: `stated_before`.
A slot counts within its module and its kind: systems and observers each count from 0.
Thus `is_after` checks the module and the kind first, then the slot and its bit.
A system of another module, or an observer, with the same slot does not show.

## Functions

| Function | Result |
| --- | --- |
| `is_after` | Whether a system states that it runs after another. |
| `list_after` | Fills the places of the systems it runs after, and gives how many. |
| `bridge_system_after` | Claims the world and calls `list_after`. -1 for a place past the list. |
