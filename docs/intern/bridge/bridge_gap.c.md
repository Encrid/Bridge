# src/bridge/bridge_gap.c

This file refuses and keeps `failure_gap` of the deployment: `docs/extern/bridge.h.md`, *Failures*.

## The key

`bridge_create` refuses 0 as unset. It refuses a negative value too, unless that value is `BRIDGE_NONE`.
The records of the refusals are in `docs/extern/bridge.h.md`, *The deployment*.
Else the world keeps the value, for `docs/intern/say/say_gap.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_gap` | Refuses `failure_gap`, or keeps it in the world. 1 with a record if refused. |
