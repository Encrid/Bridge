# src/bridge/bridge_write.c

This file applies a list of edits for the host as a module: `bridge_write`.

## The queue

`queue_all` puts each edit into the queue of the module through its own entry: `abi_attach`, `abi_detach` or `abi_destroy`.
So each grant, type and id is checked as for a call of the module.
An attach first stages its value and its items in the scratch arena of the module, where the entry reads them: `docs/intern/bridge/bridge_stage.c.md`.
A toggle edit is checked, and waits for the barrier: `docs/intern/bridge/bridge_toggle.c.md`.

A refusal at any edit sets the queue and its marks back to where they were, so no edit of the list stays. It leaves `list_from` at 0, so the next barrier counts each skip of the changes that wait.
The list takes one mark of the queue. Since the load, the marks have room for a turn of each system and one more. A barrier empties them, so no mark needs memory here.

The refusal also sets the turn of the module back, and `bridge_write` gives the turn of the list back: `docs/intern/bridge/bridge_turns.c.md`.
Then the call writes the reason, and changes nothing.

A call that did not get the world is refused too, but it gives no turn back: `owner` guards that step.
Another call holds the world then, and only that call may write `turns`.

## The barrier

`queue_all` puts the module on the work list once the whole list is queued, so a refused list leaves no work.
Then `write_now` runs one barrier: `block_barrier_once`, then `block_barrier_passes`.
The barrier folds the queue, runs the observers, counts the toggles and publishes the spans, as after a phase.
After it, `bridge_apply_toggles` sets the bits of the toggle edits, and counts their columns again.
Then `bridge_say_skipped` tells the edits that the fold skipped: `docs/intern/bridge/bridge_skipped.c.md`.

`skipped` of the module is 0 before the list, since each barrier sets it to 0. A whole list sets `list_from` to where it begins in the queue.
The last pass of an earlier call can leave changes of the observers before the list. The fold does not count a skip before `list_from`.
`write_now` keeps the count after the first pass. A later pass folds what the observers of the module queued, and its skips do not count, so the count is of this list alone.

During the barrier, `writer` of the world names the module, so the barrier does not say that count a second time.
A list of 0 edits queues nothing, and still runs the barrier, as a phase with no system would.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | The slot of the module for a type index, or `UINT64_MAX` when the module did not declare it. |
| `queue_edit` | Queues one edit through the entry of its kind, and a send through `bridge_send_edit`. 1 with the reason when refused, also when the call gave no list. |
| `queue_all` | Queues the whole list, or none of it. |
| `write_now` | Queues the list, runs the barrier and sets the toggle bits. 1 with a record when refused, or when a toggle finds no row. Else the result of `bridge_say_skipped`. |
| `bridge_write` | Claims the world and calls `write_now`. 1 when it cannot claim it. |
