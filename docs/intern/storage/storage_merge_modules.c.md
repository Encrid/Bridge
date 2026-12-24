# src/storage/storage_merge_modules.c

This file joins the section 9, the modules: `docs/intern/storage/storage_image_modules.c.md` tells the form.

## A module

The join walks the modules of the world, and each of their workers, in the order of the writer.
The delta and the base hold the same modules, so one walk reads both.

The output takes the flags and the counts of the delta, with bit 1 at 0.

When bit 1 is 1, the delta holds the tail of the block. The head of the block, `id_count` less the tail, comes from the back of the block of the base.
The tail must fit in the block, and the base must hold the head. Else the join refuses: `a module of the delta keeps ids that its image does not hold`.
When bit 1 is 0, the delta holds the whole block, and the join skips the ids of the base.
The queue always comes from the delta, and the join skips the queue of the base.

Each read checks its length against the end of the section first.
A count of the delta that passes the section is then a refusal, not a read past the end.

## Functions

| Function | Result |
| --- | --- |
| `move` | Copies bytes of a stream to the output, or skips them when there is no output. |
| `move_queue` | Copies or skips a queue: its marks, then each change. |
| `put_head` | Puts the flags and the counts of the delta, with bit 1 at 0. Gives the flags, and the count of ids of each stream. |
| `merge_module` | Joins one module or worker. |
| `storage_merge_modules` | Joins the section 9. |
