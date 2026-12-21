# src/bridge/bridge_gap.c

This file refuses and keeps `failure_gap` of the deployment: `docs/extern/bridge.h.md`, *Failures*.

## The key

0 is unset, and `bridge_create` refuses it with `failure_gap is unset`.
A value below 0 that is not `BRIDGE_NONE` is refused with `failure_gap is <number>, which is neither a time nor BRIDGE_NONE`.
Else the world keeps the value, for `docs/intern/say/say_gap.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_gap` | Refuses `failure_gap`, or keeps it in the world. 1 with a record if refused. |
