# src/storage/storage_hold.c

This file sizes the heap that orders the runs of the queues at a barrier.

## The size

The heap holds each module that has queued a change, and each worker of a split system has a queue too.
So the heap needs room for the modules of the budget and for each worker. That sum can pass 32 bits, so it has the size of an address.

## Functions

| Function | Result |
| --- | --- |
| `storage_hold_runs` | Gives the heap room for `modules` queues. 1 if the memory is short. |
