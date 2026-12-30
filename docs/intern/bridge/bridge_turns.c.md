# src/bridge/bridge_turns.c

This file gives the turns of a refused call back.

Each call of a module takes a turn, and so does each list of `bridge_write`: `turns` in `docs/intern/inside.h.md`.
The count is in the image, and `bridge_checksum` hashes the image.
So a refused load, a refused reload and a refused write give their turns back. Else 2 peers with equal storage have 2 checksums until their next barrier.

The changes that wait in a queue keep their order, since no change of the refused call stays.
A barrier starts the count again. If the call ran one, the count goes back to 0.
A refused reload can run one first, and then call the new instance: `docs/intern/reload/reload_waiting.c.md`.
A write that comes while another call holds the world gives nothing back: `docs/intern/bridge/bridge_write.c.md`.

A reload that fails on a backend that holds 1 instance runs a barrier: `docs/intern/reload/reload_fail.c.md`. So it ends at 0 too.

## Functions

| Function | Result |
| --- | --- |
| `bridge_give_turns` | Sets `turns` of the world back to `turns`, or to 0 if a barrier ran since the count `barriers`. |
