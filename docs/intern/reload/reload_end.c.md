# src/reload/reload_end.c

This file ends the old instances of a reload.
`docs/intern/reload/reload_rows.c.md`, *The order around the shutdown*, tells when.

## Beside a new instance

The new instances are there already, and hold types of the same names. 3 things keep them apart from the `shutdown` of an old one:

- The old record has the new one as its `lender`. So the old instance takes ids and bytes from what the new one left: `docs/intern/bridge/bridge_reload.c.md`, *One supply of ids and bytes*.
- `show_olds` hides each new type for that time, and shows the type that it replaces. So `find`, `describe` and `clone` see the types that the old instance knows.
- `deaf` of each new record is true, so no observer of a new instance hears a change of a shutdown. If the old instance ends first, there is none yet either.

Each old instance of a list ends before the first new one takes its place.
So the types that end do not go while another old instance of the list still runs, and the order of the loads changes nothing.

## Functions

| Function | Result |
| --- | --- |
| `reload_end_old` | Shuts an old instance down, applies its changes, and destroys the instance and its image. |
| `show_olds` | Hides the new types and shows those of before, or the other way round. |
| `deafen` | Makes each new instance of the list deaf, or lets it hear again. |
| `end_beside` | Ends an old instance whose new one is there already. Notes in `kept` if its `shutdown` took bytes of the persistent arena. |
| `reload_end_olds` | Ends each old instance of the list, and checks the types again. 1 and why if a move is not possible any more. |
