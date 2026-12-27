# src/schedule/schedule_slices.c

This file hands the slices of the split systems to the threads, and folds what they gave.

## The hand-out

When a job of a module with workers is handed out, each worker gets a job of its own.
The job of a worker holds the same list. `schedule_run_job` runs on a worker only the systems with slices.
Before the hand-out, `sync_worker` copies the layout of the header and the span region from the module into the worker.
It copies the header and the spans only when the module was published again, or a system filtered its spans: `published` counts both.

A barrier counts only the modules in `published`. A worker can be on the work list too, for its own changes. If its count grew there, it would equal that of the module, and the slice would keep the old spans.

A new worker starts with a `published` that differs from that of the module, so its first hand-out copies.
A pinned module gives the jobs of its workers to its own thread, so its slices run one after another.

First, `sync_worker` gives the worker the 2 fields of `module_t` that change after the clone and that a slice reads: `access_at` and `declared_count`.
A `find` of a type in a system with no slices adds a slot at the barrier, and the publish then moves the access table. The lists of the slots do not move.

## The fold

Each slice writes the result of its call in its own `slice_t`, so no two threads write one field.
After the batch, `schedule_fold_slices` merges each slice into the system, from slice 0 up.
The system failed if a slice failed, with the reason of the first such slice. One failure counts for the system.
It ended, or asked again, if a slice did. The calls and the time of the slices add up.

Thus the profile counts each slice as a call. The trace gives a begin and an end for each slice, with the name of the system.

## Functions

| Function | Result |
| --- | --- |
| `sync_worker` | Copies the layout of the header and the span region of the module into a worker, when the module changed them. |
| `schedule_hand_slices` | Adds a job for each worker of the module of a job to the batch. |
| `fold_one` | Folds the result of one slice into the system, and clears the slice. |
| `schedule_fold_slices` | Folds each slice of a system, in slice order. |
| `schedule_room_slices` | Grows the room of a dispatch, of the pool and of the runs of a barrier for the workers. 1 if the memory is short. |
