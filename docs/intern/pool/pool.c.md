# src/pool/pool.c

This file makes and unmakes the pool of threads that a phase runs on.

## A pool made

1. Allocate the pool, an index for each of `most_jobs` jobs, the event `done` and the workers.
2. If one of them is missing, start no worker.
3. Start each worker in turn: the event that wakes it, then its thread, with `stack` bytes of stack.
4. If a worker does not start, stop.
5. If not every worker started, destroy the pool and give null.

A worker counts only when its thread runs.
So a pool that could not start every worker is unmade a worker at a time, and nothing half made is left.
A pool of 0 workers, or for 0 jobs, still allocates one of each, so that each allocation has a length.

## The jobs of the slices

Each slice of a split module past the first one is 1 more job of a batch: `docs/intern/schedule/schedule_slices.c.md`.
So a level can have more jobs than `[budget] systems`, and the start of a split module calls `pool_make_room`.
It runs between 2 batches. A thread that wakes late finds no job left, so it does not read `order` then.

## A pool unmade

`pool_destroy` sets `quit`, and then, for each worker that runs, sets its event, waits for its thread to end and frees its event.
Then it frees the event `done`, the workers and the indexes of `order`.
The wait has no limit, so the caller must not hold the loader lock of Windows: `docs/extern/bridge.h.md`, *bridge_destroy*.

## Functions

| Function | Result |
| --- | --- |
| `start_worker` | Starts worker `i`: its event, then its thread. It counts the worker only when the thread runs. 0, or -1 if it cannot start. |
| `pool_create` | Makes a pool of `workers` threads, each with a stack of `stack` bytes, that can run `most_jobs` jobs at one time. Null, with what was made unmade, if there was not the memory. |
| `pool_make_room` | Makes the room for `jobs` jobs at one time. False if the memory is short, and then the old room stays. |
| `pool_destroy` | Ends each worker that runs, and frees the pool. A null `p` is nothing to free. |
