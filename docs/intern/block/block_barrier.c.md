# src/block/block_barrier.c

This file runs the barrier: what happens between two phases, in an order that never changes.
`docs/intern/block/block.h.md`, *A phase and its barrier*, tells what a barrier is for.

## The steps of a barrier

1. to 5. `block_apply` applies the queues and writes the views: `docs/intern/block/block_apply.c.md`, *The steps of an apply*.
6. The observers of what changed run in their phase: `docs/intern/abi/abi_system.c.md`, *observe*. This run adds 1 to `ticks`, so a later level sees the marks of this barrier.
7. `schedule_clear_triggered` leaves no observer pending, and the count of lifecycle calls goes back to 0.
8. The failure budgets of each module with work are settled: `src/schedule/schedule_account.c`.
9. The log ring of each module with work is drained to the sink: `docs/intern/block/block_log.c.md`, *The log ring*.
10. The work list keeps the modules that still have work: `docs/intern/block/block_work.c.md`.
11. The count of barriers goes up by 1.

Step 2 sorts the work list at its end, and step 8 sorts it again: `docs/intern/block/block_sort.c.md`.
An exclusive system runs steps 1 to 5 alone at each change: `docs/intern/abi/abi_now.c.md`.

## The trace

While a host listens, `block_barrier_once` tells it the begin of the barrier before step 1, and the end after step 11.
The spans of the observers of step 6 thus nest inside the span of their barrier.
Each pass is one span, so the count of spans matches the count of step 11: `docs/intern/schedule/schedule_trace.c.md`.
The apply at a change of an exclusive system tells the host nothing, since the span of that system covers it.

## Passes

`block_barrier` runs the steps above, and then runs them again at once while both of these hold:

1. A module has a change in its queue, which the observers of the last barrier queued.
2. Fewer than `observer_passes` barriers ran in this call.

Each pass is a whole barrier with the eleven steps, so each rule of a barrier holds for it: `docs/extern/bridge.h.md`, *Observer passes*.
A barrier whose observers queued nothing ends the passes, since the next barrier would apply nothing.
`block_barrier_once` and `block_barrier_passes` run the first pass and the others apart, so a caller can read a count between them.

## The modules with work

A module that ran no code, queued nothing and has no observer to publish needs nothing from a barrier.
It has no id to hand out or to top up, no change to apply, no fault to count, and no log line.
So steps 1, 2, 3, 8 and 9 walk only the work list: `docs/intern/block/block_work.c.md`.
A barrier with no change visits no idle module.

An image can hide the work of one. The barrier after it finds that: `docs/intern/block/block_apply.c.md`, *The first apply after an image*.
Step 4 visits each running module only after a change of the columns of a table or of the layout: `docs/intern/block/block_publish.c.md`.

## An observer at the barrier

An observer subscribes to a change, and not to a phase.
So it runs at the barrier that applied the change, after the layout changed and the spans were published again.
It reads the state that the change made.

What an observer queues is applied at the next barrier, and not at this one: one hop for each barrier.
A chain of three observers, each one reacting to the one before, settles in three barriers.
A barrier that applied changes until nothing changes would have no bound: one cycle, and the barrier never ends.
With one hop for each barrier, a cycle becomes a stream of work and not a hang.
A cycle is legal, so nothing refuses it. `observer_passes` keeps the bound: one call runs that many barriers at most.

## The count of a module

Storage that runs out does not stop a world.
A barrier that has no table or no columns for an entity leaves the entity as it was: `docs/extern/bridge.h.md`, *Running out*.
The barrier then counts as one that the module which asked failed in, beside what its systems did.
A destroy that the module may not do counts the same way: `src/storage/storage_settle.h` marks both.
`src/schedule/schedule.h` gives the rules of the counts of a module and of its systems, and `src/schedule/schedule_account.c` settles them in step 8.

## Functions

| Function | Result |
| --- | --- |
| `finish_barrier` | Ends a barrier once its observers ran: no observer pending, the failure budgets settled, each log drained, the work list kept, and the barrier counted. |
| `block_has_queued` | Gives whether a module on the work list has a change in its queue. |
| `block_barrier_once` | Runs one pass of a barrier, with the steps of *The steps of a barrier*. While a host listens, a trace begin comes before them and a trace end after. |
| `block_barrier_passes` | Runs the passes after the first one, by the rules of *Passes*. |
| `block_barrier` | Runs a barrier, and runs it again by the rules of *Passes*. |
