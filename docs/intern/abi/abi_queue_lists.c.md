# src/abi/abi_queue_lists.c

This file queues an attach of a type with lists: the value, then the items that the module hands over.

## The form

A head whose `at` is not 0 names `count` items in the scratch arena. They follow the value in the queue, each list at a multiple of 8.
In the queue, `at` counts from the start of the value: `docs/extern/bridge_abi.h.md`, *queued*.
A head whose `at` is 0 keeps up to its room in the row.
The whole change counts in `changes`. When it does not fit, `queue_change` refuses it as for each change.

Each byte of the change that no value and no item fills is 0. An image and the checksum read a queue that waits, so 2 equal worlds must have equal bytes there.

## Functions

| Function | Result |
| --- | --- |
| `read_items` | Reads a head out of the value that the module gave. |
| `check_list` | Refuses a list that counts past its room in the row, or whose items lie outside the scratch arena. |
| `count_bytes` | How long the change is: the value, then each list of items in the scratch arena. |
| `put_items` | Copies the value and the items into the queue, and writes each `at` in the queued form. |
| `abi_queue_lists` | Checks each list and queues the change. 1 with a refusal. |
