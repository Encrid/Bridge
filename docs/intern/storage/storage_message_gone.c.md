# src/storage/storage_message_gone.c

When a message type goes, this file marks its records, so that no new type with its id reads them.
`storage_undeclare` calls it for a type of `BRIDGE_MESSAGE`.

## Functions

| Function | Result |
| --- | --- |
| `storage_drop_messages` | Writes `UINT32_MAX` as the type id of each record of the type. The records keep their place, since the lists of observers name them by offset. |
