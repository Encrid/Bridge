# src/storage/storage_message.c

This file keeps the batch of messages, and the lists of the observers that hear them.

## The batch

`messages` of the world is a block of the host memory, `[budget] messages` long. `message_used` is the end of its last record.
Each record is the type id and the size, 4 bytes each, then the value, padded to 8 bytes.
The first barrier after a call of the host empties it: `bridge_enter` sets `messages_fresh`, and `storage_apply` reads it.
A record whose type went has the id `UINT32_MAX`: `docs/intern/storage/storage_message_gone.c.md`.

## The hearers

Each message type keeps a list of its observers: `hearers`, linked by `next_hearer`.
A send calls each of them with the offset of its value in the batch, in place of an id.
At the publish, the list of an observer gets a copy of each value, one after another, from a multiple of 8.

## Functions

| Function | Result |
| --- | --- |
| `storage_hear_messages` | Links an observer first among the hearers of its type. |
| `storage_unhear_messages` | Takes an observer out of the hearers of its type. |
| `storage_send` | Appends a record to the batch, and tells each hearer where its value is. 1 when the batch has no room. |
| `storage_write_messages` | Writes the list of a message observer into the private memory: the values that it heard. 1 when they do not fit. |
| `storage_read_messages` | Copies the values of one type that fit in the room of the host, and gives how many records of the type the batch holds. |
