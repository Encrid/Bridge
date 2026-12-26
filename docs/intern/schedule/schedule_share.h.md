# src/schedule/schedule_share.h

This header gives a worker the fields of its module that change after the clone.
`src/schedule/schedule_slices.c` includes it.

## The fields

`sync_worker` calls `schedule_share_fields` at each hand-out, before it copies the layout.
It copies `access_at`, `spans_end`, `declared`, `policy`, `may_write`, `writable`, `declared_count`, `asked_count` and `found_count`.
A slice reads each of them, and the module sets each of them after the clone.
A `find` of a new type in a system with no slices grows the list of types, and the next publish moves the access table.
These fields cost a few stores, so they are copied at each hand-out.

Each other field that a publish, a refill or a reload sets is one that the worker keeps for itself, or never reads.
Its spawn block, its log ring and its entry in the work list are its own. A reload sets its fields before the clone.

## Functions

| Function | Result |
| --- | --- |
| `schedule_share_fields` | Copies into a worker the fields of its module that a slice reads and that change after the clone. |
