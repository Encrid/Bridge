# src/reload/reload_return.c

This file gives the ids and the share of the persistent arena back to the old record.
A reload does that if it fails after the old instance took from the new one.

The new record has copies of both: `docs/intern/reload/reload_record.c.md`, *What the new record takes over*.
A reload that fails before the `shutdown` of the old instance drops these copies, and the old record is as it was.
After such a `shutdown`, the ids and the bytes that it used came from the new record. They hold entities and values now, so they stay used:

- The ids that the `shutdown` took come first in the block of the old record, and `id_next` passes over them.
- The ids that the refused `reload` took come next. They name no entity, so they are free again.
- The bytes that its own `shutdown` took are free again too, since what it wrote goes with it.

The bytes of the arena follow the old `shutdown`:

- If it took none, the old record keeps its share as it was. So any number of refused reloads uses nothing. The bytes that such a reload grew the share by go back too.
- If it took bytes, a value can hold their offset, so they cannot move. The bytes that the refused `reload` took lie before them. The arena has 1 end and no list of holes, so both stay used, and the old record takes the share of the new one.

The second case comes at most 1 time for each `shutdown`. After it, the module has no instance until a reload is taken.

## Functions

| Function | Result |
| --- | --- |
| `put_ids` | Puts the ids into the block of the old record. `taken` is how many the new record had given before its own `shutdown`. |
| `put_share` | Gives the ranges of the share to the old record, and the cursor from before the `shutdown` of the new instance. |
| `reload_get_taken` | Reads the ids and the bytes that a record gave out until now. |
| `reload_return_cursors` | Gives back the ids if the old instance had a lender, and the share if its `shutdown` took bytes. |
