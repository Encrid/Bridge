# src/reload/reload_waiting.c

This file runs the barrier of the changes that wait when a reload begins.
`docs/extern/bridge.h.md`, *Changes that wait at a reload*, tells the host what that means.

## Why a barrier

The checks and the try of a reload need the rows as they are when the rows move.
To work out what a waiting change will do is a second copy of the barrier: the fold, the room, the husks and the cascades. Each difference between the 2 was a fault.
So the real barrier runs, and the rest of the reload finds nothing that waits.

It is a whole barrier, and it runs before the systems of the old instance go.
An apply alone would leave each event in an observer that the reload drops. No observer of the new instance hears it later, and so it would be lost.

It runs after the checks of the call, so a wrong call changes nothing.

## What can still wait

| Source | What happens |
| --- | --- |
| The queue of a module | The barrier empties it. If an observer of the last pass queued more, the reload is refused. |
| A holder that a cascade reached, and that had no room to go | It stays. Only a barrier tries it again, and the apply of a `shutdown` does not: `docs/intern/module/module_shutdown.c.md`. So it takes no room between the try and the move. |
| An empty table that storage keeps | It only gives room back. |
| The messages of the last barrier, and the ids to hand out again | They take no table and no column. |

## Functions

| Function | Result |
| --- | --- |
| `reload_apply_waiting` | Runs the barrier if a change waits, and checks the call again, since an observer can stop the world. 1 if the reload cannot go on. |
