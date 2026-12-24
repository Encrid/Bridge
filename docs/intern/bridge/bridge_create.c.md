# src/bridge/bridge_create.c

This file makes a world of a deployment: it opens the backends, names the phases, starts the threads and builds the storage.
A world loads no module: the host loads each module after `bridge_create`.

## The parts of a world

1. Read the number of the host seam, then refuse and keep the keys of the world: `src/bridge/bridge_keys.c`.
2. Make room for the backends and the phases.
3. Open and start the backends: `src/bridge/bridge_backends.c`.
4. Take the phases: `src/bridge/bridge_phases.c`.
5. Take the pairs of `[order]`: `src/schedule/schedule_order.c`.
6. Check the budget: `src/block/block_budget.c`. The ranges of ids are held against `[budget] entities`, so it must be good before them.
7. Take the ranges of ids: `src/bridge/bridge_ranges.c`.
8. Start the threads that run a phase.
9. Make the shared block and the storage in it: `src/block/block_create.c`.
10. Make what a dispatch and a schedule are worked out in: `src/schedule/schedule_account.c`.

## When create fails

`bridge_create` gives null only when the deployment cannot start.
A record to the sink tells the reason, and `bridge_destroy` frees what was made.
These are the reasons:

- The sink or the deployment is null. No record can tell this, and a host that passed null knows it already.
- There is no memory for the world. Then a record is made without a world, and handed to the sink.
- The number of the host seam is unset, or is not `BRIDGE_HOST_ABI`.
- A key of the deployment is unset, for example `threads`.
- A flag, `profile` or `validate`, is not an item of `enum bridge_flag`.
- `table_growth` is below 100, or `table_hash_fill` or `table_retry` is not 1 to 99.
- The deployment has no backend, or no phase.
- A backend or a phase has no name, or has the name of another.
- A pair of `[order]` says nothing, or contradicts another pair.
- A budget cannot be satisfied: `docs/intern/block/block_budget.c.md`, *The budget of a deployment*.
- The library of a backend does not open or lacks an entry, or the backend does not start.

## The threads

`threads` is the number of threads that run a phase, and it counts the thread that calls `bridge_run_phase`.
Bridge does not guess it, so an unset `threads` is refused.
Each worker gets a stack of `stack` bytes. Bridge gives the size to `os_thread_start` of mosl as it is, and refuses an unset `stack` too.
The pool has `threads - 1` workers, and room for `[budget] systems` jobs.
A job is the systems of one module in one level, so there are never more jobs than systems.

## The numbers of the seams

Each of the three seams has a number: the host seam, the backend seam and the module seam.
A host, a backend and a module are each built at their own time, so a side can state another number.
A struct read at offsets that the other side does not use is an error that nobody would see.
So Bridge refuses a side that states another number, before it reads more of that side.
Each number is first: in the struct, or in the entries.

The host states `BRIDGE_HOST_ABI` first in `bridge_config_t`, and `bridge_create` refuses another number, with a record that tells both numbers.
`src/backend/backend.c` checks the backend seam, and `src/module/module_check.c` checks the module seam.
All three numbers are 1 until there is a release: a tagged version given to something that is not built again with it.
After the first release, a change to what a seam lays out or means increments the number of that seam, and only that number.

## Functions

| Function | Result |
| --- | --- |
| `make_bridge` | Gives an empty world that knows its sink. If there is not the memory, it hands the sink a record of its own and gives null. |
| `check_config` | Refuses a number of the host seam that is unset or another. It also refuses what `bridge_take_keys`, `bridge_take_gap` and `bridge_take_clock` refuse. Then makes room for the backends and the phases. 1, with a record, if refused. |
| `start_pool` | Refuses an unset `threads` or `stack`, and starts the threads that run a phase. 1, with a record, if refused. |
| `build_bridge` | Makes each part of the world that the deployment states. 1, with a record, at the first part that is refused. |
| `bridge_create` | Makes a world of a deployment. Gives the world, or null if the deployment cannot start. |
