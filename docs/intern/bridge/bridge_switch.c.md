# src/bridge/bridge_switch.c

This file turns a system or an observer off and on for the host: `bridge_set_system` and `bridge_system_on`.
`docs/extern/bridge.h.md`, *Turning a system off*, tells what a host gets. `docs/decisions/system_switch.md` tells why.

## The flag

The switch is `off` of the system. A new system has it at 0, so it starts on.
`schedule_is_due` reads it first, so an off system takes no turn, gets no call and counts no run.
`abi_hear` reads it too, so an off observer keeps no change.
The schedule does not change: the system keeps its job, its level and the barriers around it.
`seen` stays the tick of the last run, so a filter sees each change since then at the next run: `docs/intern/storage/storage_stamp.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `set_now` | Refuses a call that `bridge_check_entry` refuses, and a place past the list, with a record. Else sets `off`. |
| `bridge_set_system` | Claims the world as a write and calls `set_now`. 1 when the claim fails. |
| `bridge_system_on` | Claims the world as a read, and gives 1 for a system that is on. 0 when it is off, and -1 when the place or the claim fails. |
