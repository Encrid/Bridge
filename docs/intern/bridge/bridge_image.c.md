# src/bridge/bridge_image.c

This file gives the host an image of the world, a delta and its checksum: `bridge_take_image`, `bridge_take_delta` and `bridge_checksum`.
`docs/extern/bridge.h.md`, *bridge_take_image*, tells what a host gets. For a delta, `docs/extern/bridge.h.md`, *bridge_take_delta*, tells it.

## Functions

| Function | Result |
| --- | --- |
| `mark_rows` | Refreshes the marks of the rows: `docs/intern/storage/storage_marks.c.md`. Else gives false, with a record. |
| `bridge_take_image` | Claims the world, refreshes the marks and calls `storage_take_image`. -1 if the claim fails, the world stopped or the refresh fails. |
| `take_delta` | Refreshes the marks and calls `storage_take_delta`, or refuses with a record while `track_changes` is off. |
| `bridge_take_delta` | Claims the world and calls `take_delta`. -1 if the claim fails, the world stopped or the delta is refused. |
| `bridge_checksum` | Claims the world and writes the hash of `storage_sum_image` into `out`. -1 with a null `out`, if the claim fails or the world stopped. |
