# src/bridge/bridge_relay.c

This file answers `bridge_relay`: it carries an old value of the host to the layout of now.
`docs/extern/bridge.h.md`, *Carrying a value to a new layout*, tells what a host gets.

## The stand-in module

The rules of a relay refuse through a module, and read the world through it.
A relay for the host has no module, so `relay_now` makes a stand-in on its stack, with the world and nothing else.
It declares nothing and accepts no loss, so the code of a reload runs on it as it is, and changes nothing in the world.
Its reason, when it refuses, becomes the record of the call.

## Functions

| Function | Result |
| --- | --- |
| `take_room` | Takes a declared type, a state and a name for each description. |
| `relay_now` | Reads the descriptions and relays the value, with a record when refused. |
| `bridge_relay` | Claims the world and calls `relay_now`. -1 when it cannot claim it, or for a null `r`. |
