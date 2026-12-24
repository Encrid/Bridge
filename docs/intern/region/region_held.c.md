# src/region/region_held.c

This file counts the bytes of a region that somebody holds.

`used` of a region is where the space that was never used begins. A piece that comes back before the last one leaves a gap below `used`: `docs/intern/region/region.h.md`, *The gaps*.
So the bytes in use are `used` less the length of each gap.

## Functions

| Function | Result |
| --- | --- |
| `region_get_held` | Gives the bytes of all the pieces that a region handed out and that did not come back. |
