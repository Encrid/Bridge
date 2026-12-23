# src/abi/abi_range.c

This file moves the persistent arena of a module to its next range.
`docs/intern/abi/abi_alloc.c.md`, *The persistent arena*, tells what a share is.

## The next range

The ranges of a share are in `owned`.
A request that the current range cannot hold takes the next range.
This goes on until a range holds the request, or until no range stays.
The rest of each range before stays unused.

## Functions

| Function | Result |
| --- | --- |
| `abi_take_range` | Goes to the next range of the share until the request fits, or no range is left. |
