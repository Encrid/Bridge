# src/storage/storage_workers.h

This header folds what the workers of a module counted at a barrier into the module.

## The fold

A worker queues the changes of its slices, so storage counts their faults on the worker.
Those faults are the changes left for want of a budget, the barred destroys and the attaches of a held id.
The module answers for its slices, so `settle_all` adds the counts of each worker to the module before it tells any module.
So one record tells the module of each fault, as at a `split` of 1, and the failure budget of the module counts it once.
`changed_now` of a worker also goes to the module, so a change of a slice counts as a change of the module.
The account of the same barrier sets `changed_now` of each worker with work to 0.

## Functions

| Function | Result |
| --- | --- |
| `fold_worker` | Adds the counts, `skipped` too, and `changed_now` of one worker to the module, and sets the counts of the worker to 0. |
| `storage_fold_workers` | Folds each worker of each module of the work list. A module with no workers is left as it is. |
