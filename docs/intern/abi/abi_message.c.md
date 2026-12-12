# src/abi/abi_message.c

This file checks message types and their observers, and holds the entry `send`.
`docs/decisions/messages.md` is the record. `docs/extern/bridge_abi.h.md`, *send*, tells the contract.

## The checks

A message type is a declared type whose storage is `BRIDGE_MESSAGE`. It needs `[budget] messages`, since the batch holds it.
`abi_count_in` counts its fields by the kinds of `UNSENT`, and one is enough to refuse it.

Each term of a message observer names a message type, read with `BRIDGE_AND`. A term of any other query names none.
An observer of `BRIDGE_ON_MESSAGE` hears that event alone, with one term, since its list holds values of one size.

## The send

`abi_send` checks the slot as `attach` does, with `abi_check_written`, then the storage of the type.
A tag takes only `BRIDGE_ZEROED`. Else the value lies in the scratch arena, with the size of the type.
It queues a change of `CHANGE_SEND`, with id 0, which the barrier applies with `storage_send`.

## Functions

| Function | Result |
| --- | --- |
| `abi_check_message` | Refuses a declared message type with no batch, or with a field that a message may not have. 1 with a refusal. |
| `abi_check_events` | Refuses events that are unset or unknown, and `BRIDGE_ON_MESSAGE` with another event or more than one term. |
| `abi_check_heard` | Refuses a term of a message observer that names no message, or is not read with `BRIDGE_AND`, and a term of a message elsewhere. |
| `abi_send` | `send(slot, ptr)`: queues the message. 1 with a refusal. |
