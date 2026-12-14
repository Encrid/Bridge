# src/bridge/bridge_image.c

This file gives the host an image of the world and its checksum: `bridge_take_image` and `bridge_checksum`.
`docs/extern/bridge.h.md`, *bridge_take_image*, tells what a host gets.

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_image` | Claims the world and calls `storage_take_image`. -1 if the claim fails or the world stopped. |
| `bridge_checksum` | Claims the world and writes the hash of `storage_sum_image` into `out`. -1 with a null `out`, if the claim fails or the world stopped. |
