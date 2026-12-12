# src/bridge/bridge_toggle.c

This file sets the bits of toggle rows for the host: the edits of kind `BRIDGE_EDIT_TOGGLE` of `bridge_write`.
`docs/extern/bridge.h.md`, *bridge_edit_kind*, tells what a host gets.

## Before and after the barrier

No entry of a module sets a toggle bit, since a module writes its bits in its columns.
So `bridge_check_toggle` checks a toggle edit while the list is queued, and queues nothing for it.
It refuses a type that is no toggle, a type that no grant lets the module write, and the id 0.

`bridge_apply_toggles` runs after the barrier of the call, so an attach of the same list has made the row.
It sets or clears each bit with `storage_set_toggle`, which counts the column again, so the count stays right.
An entity that holds no row of the type gets a record, and the other edits still apply.
With `validate` on, it then sets the new hashes, so the next system draws no warning for a bit that the host turned.

## Functions

| Function | Result |
| --- | --- |
| `bridge_check_toggle` | 0 for a toggle edit that may apply. 1 with the reason for any other kind, or a toggle that is refused. |
| `is_on` | Whether the value of a toggle edit is a byte other than 0. No value is off. |
| `bridge_apply_toggles` | Sets the bits of the toggle edits of a list. 1 when an entity has no row of the type. |
