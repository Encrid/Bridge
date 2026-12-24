# src/abi/abi_range.c

This file moves the persistent arena of a module to its next range.
`docs/intern/abi/abi_alloc.c.md`, *The persistent arena*, tells what a share is.

## The next range

The ranges of a share are in `owned`.
A request that the current range cannot hold takes the next range.
A range that is too small for the request is passed over.
If no range holds the request, nothing changes, so a refused `alloc` or `bridge_alloc` leaves the image as it was.

The rest of each range before stays unused. The image holds these bytes, as they lie before the next free byte of the share.
So `abi_take_range` clears them.

## Functions

| Function | Result |
| --- | --- |
| `abi_take_range` | Goes to the next range of the share that holds the request, and clears what it passes over. Changes nothing if no range holds it. |
