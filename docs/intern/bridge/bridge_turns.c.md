# src/bridge/bridge_turns.c

This file gives the turns of a refused call back.

Each call of a module takes a turn, and so does each list of `bridge_write`: `turns` in `docs/intern/inside.h.md`.
The count is in the image, and `bridge_checksum` hashes the image.
So a call that is refused gives its turns back. Else 2 peers with equal storage have 2 checksums until their next barrier.

The changes that wait in a queue keep their order, since no change of the refused call stays.
A barrier starts the count again. If the call ran one, there is nothing to give back.

## Functions

| Function | Result |
| --- | --- |
| `bridge_give_turns` | Sets `turns` of the world back to `turns`, if the world still has the count `barriers`. |
