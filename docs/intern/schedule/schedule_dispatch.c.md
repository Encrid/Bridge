# src/schedule/schedule_dispatch.c

This file runs one system: it tells the module which system runs, makes the call, and keeps what the call gave.

## The culprit

Before the call, `run_system` writes in the header of the private memory of the module which system runs.
It writes `barriers`, `place`, `system` and `observer`. Each line that the module then writes to its log carries them.
Two systems that conflict never run at the same time.
So at one time only one system can write a given component, and the header names it: it is the culprit of a bad write.

`system` is the slot of the system, which the module got when it registered the system: `docs/intern/abi/abi_subscribe.c.md`, *The slot*.
`run_system` takes it from `slot` of the system.
For an observer, it is the slot among the observers, and `observer` is 1.

`write_call` writes these, and `access`: the row of the system among the rows of the module, systems first and then observers.
The backend checks each read and each write in place against that row: `docs/intern/storage/storage_access.c.md`.
After the call, `system` is `UINT32_MAX`, and `observer` and `access` are 0.
While the system runs, `running` and `turn` of the module hold the system and its turn.
The entries that the system calls read them: `src/abi/abi_calls.c` checks the stated changes, and `src/abi/abi_entry.h` marks the turn in the queue.

## Slices

A system with slices writes the result of its call in the `slice_t` of its slice, and a system without slices in `one`.
So two slices of one system never write one field: `docs/intern/schedule/schedule_slices.c.md`.
On a worker, `schedule_run_job` runs only the systems with slices.
In a header of 152 bytes, `slices` is the count of slices of a system with slices, and 1 for any other system.

## The work limit

What is left of a work limit only goes down, so `call_system` sets the limit again before every call.
It does this only if `work_limit` of the module is above 0: `-1` is no limit, and sets nothing.

## A failed call

`call_system` marks the system `failed`, with the reason in `why`, in three cases:

| Case | Reason |
| --- | --- |
| The call did not return, for example a trap. | The text of the error of the backend. |
| An entry refused a request during the call, and set `refused` of the module. | The reason of the module, in `why` of the module. |
| The call returned a status that is neither 0, nor `BRIDGE_END`, nor `BRIDGE_AGAIN` from a system. | That it answered the status. |

`src/schedule/schedule_run.c` counts the failure after the level ends.

## The end of the run

A call that returns `BRIDGE_END` is no failure: `call_system` sets `ended` of the system, and gives no reason.
A system that returns `BRIDGE_AGAIN` sets `again` of the system, in the same way. From an observer, `BRIDGE_AGAIN` is a failure.
The thread of the job only marks the system. The thread that asked for the phase writes the record after the level.
`docs/intern/schedule/schedule_account.c.md`, *The end of the run* tells that step.

## The time

When `profile` of the world is on, `run_system` reads `bridge_now` before and after the call, and adds the span to `nanos` of the system.
It adds 1 to `calls` for each call of a system or an observer. A system that is not due makes no call, so it adds nothing.
When `profile` is off, it reads no clock and writes nothing: the cost is one test.
`src/bridge/bridge_profile.c` gives the counts to a host.

## The check

When `validate` of the world is on, `after_call` checks the columns after the call: `src/schedule/schedule_validate.c`.
It names a system whose write no term of it declared, as *The culprit* tells.
When `validate` is off, it makes no check, and the cost is one test.

## Functions

| Function | Result |
| --- | --- |
| `call_system` | Sets the work limit, calls the system, and marks it failed with a reason, ended, or asked again, by what the call gave. |
| `after_call` | Times the run when `profile` is on, checks the columns when `validate` is on, then clears the header. |
| `write_call` | Writes in the header which system runs, its row of access, and how many slices it has when the module splits. |
| `run_system` | Writes which system runs in the header, and calls it between the two steps of the trace when a host listens. Then `after_call` ends the run. |
| `schedule_run_job` | What a thread runs: the due systems of one job, in the order the module registered them. The main job notes in `called` which ones are due, for the count after the level. A worker notes nothing. |
