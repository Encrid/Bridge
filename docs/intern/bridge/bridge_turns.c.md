# src/bridge/bridge_turns.c

This file gives the turns of a refused call back.

Each call of a module takes a turn, and so does each list of `bridge_write`: `turns` in `docs/intern/inside.h.md`.
The count is in the image, and `bridge_checksum` hashes the image.
So a refused load and a refused write give their turns back. Else 2 peers with equal storage have 2 checksums until their next barrier.

The changes that wait in a queue keep their order, since no change of the refused call stays.
A barrier starts the count again. If the call ran one, there is nothing to give back.
A write that comes while another call holds the world gives nothing back: `docs/intern/bridge/bridge_write.c.md`.

A refused reload gives no turn back. It puts the old instance on the work list, since the next barrier must publish its spans again.
The work list is in the image too, so the image differs until that barrier in each case.

## Functions

| Function | Result |
| --- | --- |
| `bridge_give_turns` | Sets `turns` of the world back to `turns`, if the world still has the count `barriers`. |
