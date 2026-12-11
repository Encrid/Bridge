# src/bridge/bridge_write.c

This file applies a list of edits for the host as a module: `bridge_write`.
`docs/decisions/host_api.md` tells why the edits apply in a barrier at the call.

## The queue

`queue_all` puts each edit into the queue of the module through its own entry: `abi_attach`, `abi_detach` or `abi_destroy`.
So each grant, type and id is checked as for a call of the module.
An attach copies its value into the scratch arena of the module first, as the entry reads it there.

A refusal at any edit sets the queue and its marks back to where they were, so no edit of the list stays.
Then the call writes the reason, and changes nothing.

## The barrier

`write_now` runs one barrier once the whole list is queued: `block_barrier`.
The barrier folds the queue, runs the observers, counts the toggles and publishes the spans, as after a phase.
So no write of the host touches a toggle bit outside a barrier, and the count of each toggle stays right.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | The slot of the module for a type index, or `UINT64_MAX` when the module did not declare it. |
| `queue_edit` | Queues one edit through the entry of its kind. 1 with the reason when refused. |
| `queue_all` | Queues the whole list, or none of it. |
| `write_now` | Queues the list and runs the barrier. 1 with a record when refused. |
| `bridge_write` | Claims the world and calls `write_now`. 1 when it cannot claim it. |
