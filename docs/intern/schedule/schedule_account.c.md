# src/schedule/schedule_account.c

This file gives the room in which a dispatch and a schedule work, and the settlement of the failure budgets at a barrier.
It also notes each system that gave `BRIDGE_END` or `BRIDGE_AGAIN`.
The rules of the budget are in `docs/intern/schedule/schedule.h.md`, *The failure budget*.

## The room

`schedule_room` runs once, at create, from `src/bridge/bridge_create.c`.
It allocates these arrays, where `n` is `max_systems`, which is `[budget] systems`.
`block_check_budget` refuses a budget of 0 systems before, so `n` is never 0:

| Array | Content |
| --- | --- |
| `run_jobs` | The jobs of a level: `n` of `schedule_job_t`. |
| `run_handed` | A pointer to each job, as `pool_run` gets them. |
| `run_lists` | The systems that the jobs list, one run of entries for each job. |
| `run_callers` | A byte for each job: 1 if the job must run on the calling thread. |
| `build_in` | The systems of the phase that `schedule_build` works on. |
| `build_bits` | The matrix of a phase: as many words of 64 bits as `schedule_get_matrix_words` gives for `n`. |

If an allocation fails, `bridge_lacks` writes a record and the function gives 1.

## The settlement at a barrier

`src/block/block_barrier.c` calls `schedule_account` at the end of each barrier, after the observers ran.
`schedule_account` settles each module of the work list, in the order of the modules: `docs/intern/block/block_work.c.md`.
A module without work has no fault, no change and no system that reached its limit, so its settlement would change nothing.
For one module, `settle_module` does these steps:

1. If `fault_now` is set, it adds 1 to `failures`, the count of the module.
2. If not, and `changed_now` is set and `failures` is above 0, it removes 1.
3. It clears `changed_now`, `fault_now` and `reached` for the next barrier.
4. It stops nothing if the module is stopped already, or if `max_failures` is not above 0.
5. It stops the module if `reached` names a system, or if a fault came and `failures` is at the limit.

A stopped module gets `stopped`, and `say_stopped` writes a record at the level `BRIDGE_ERR`.
The record names the system, or ends with the words of the fault of this barrier.
An image can state a count at the limit or above it. It stops the module only at the next fault, so the record always has a reason.
If the module states `BRIDGE_FAIL`, `bridge_stop` stops the world too.

## The end of the run

`account_job` calls `schedule_note_asks` for each system after its level, on the thread that asked for the phase.
If `ended` of the system is set, `schedule_note_asks` sets `end_asked` of the world.
If `again` of the system is set, it sets `again_asked` of the world.
Each record, at the level `BRIDGE_INFO`, names the system or the observer.
`bridge_run_phase` takes `again_asked` and `end_asked` after its barrier: `docs/intern/bridge/bridge_run.c.md`, *A phase run*.
An observer at the barrier of a load, an unload or a reload sets `end_asked` too, and the next phase that runs takes it.

## Functions

| Function | Result |
| --- | --- |
| `schedule_room` | Allocates the room of a dispatch and of a schedule, `[budget] systems` wide. Gives 0, or 1 with a record if there is no memory. |
| `say_stopped` | Writes the record that a module is stopped: by the system that reached the limit, or by its own count. |
| `settle_module` | Counts the barrier of one module against its budget, and stops the module if a count reached the limit. |
| `schedule_account` | Settles each module of the work list at a barrier. |
| `schedule_note_asks` | Sets `end_asked` or `again_asked` of the world, with a record, if `ended` or `again` of the system is set. |
