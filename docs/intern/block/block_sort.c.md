# src/block/block_sort.c

This file sorts the work list by the order of the modules: `docs/intern/block/block_work.c.md`.

## The order

A barrier writes the log lines and the reasons of the modules in the order in which the world lists them.
So each step walks the work list in that order too.
`place` of a module gives that order: `block_join_work` gives each loaded module the next number of `places` of the world.
A reload gives the new module the place of the old one.

`block_sort_work` sorts the work list by `place` with a merge sort of linked records.
`block_sort_list` first takes each record as a run of 1. In each pass `merge_work` merges the runs 2 by 2, so the runs become 2 times longer, until 1 run is left.

`settle_all` of storage sorts the list at each apply: `docs/intern/storage/storage_settle.h.md`.
The steps of an apply before that sort do not depend on the order.
`storage_doom` comes after it, and a cascade can put a module on the list. An observer can run in a worker, which comes on the list then.
So `finish_barrier` sorts again, before each log is drained.

`block_sort_work` sorts only when a module came on the list since the last sort.
The sort needs no memory and does not call itself. It makes as many passes as the base-2 logarithm of the length of the list, rounded up.

## Functions

| Function | Result |
| --- | --- |
| `merge_work` | Merges two sorted lists into one, by `place`. |
| `block_sort_list` | Sorts a list by `place`. |
| `block_sort_work` | Sorts the work list if a module came on it since the last sort. |
