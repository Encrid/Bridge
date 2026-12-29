# src/reload/reload.h

This header gives what the steps of a reload share: the reload in progress, and the functions of the steps.
`docs/intern/bridge/bridge_reload.c.md`, *The steps of a reload*, tells their order.
It includes `src/module/module.h`.

## Types

### reloading_t

A reload in progress.

| Field | Content |
| --- | --- |
| `w`, `a` | The world, and the artifact of the new instance. |
| `on`, `demands` | The backend that the artifact names, and what its config asks that backend to keep. |
| `old`, `n` | The record of the loaded instance, and the record of the instance that takes its place. |
| `extra` | How many bytes the share of the persistent arena grows by. |
| `in_place`, `last` | That the last range of the share grew where it is, and that range as it was. |
| `extra_at` | Where the added bytes are when they are a range more, from the start of the arena. |
| `side_by_side` | That the backend can hold both instances at once. |
| `err` | Why the reload failed. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `reload_refuse` | `src/reload/reload_check.c` | Says why a module is not reloaded: `docs/intern/reload/reload_check.c.md`, *Functions*. |
| `reload_check_twice` | `src/reload/reload_order.c` | Refuses a group that names a module twice: `docs/intern/reload/reload_order.c.md`, *A module named twice*. |
| `reload_lead` | `src/reload/reload_lead.c` | Puts the finders of a type after its declarers: `docs/intern/reload/reload_lead.c.md`, *The order*. |
| `reload_reach` | `src/reload/reload_lead.c` | Gives a level to each type below others: `docs/intern/reload/reload_lead.c.md`, *Functions*. |
| `reload_check_left` | `src/reload/reload_left.c` | Refuses a type that would keep an old layout: `docs/intern/reload/reload_left.c.md`. |
| `reload_check` | `src/reload/reload_check.c` | Checks a reload: `docs/intern/reload/reload_check.c.md`, *Functions*. |
| `reload_grow_share` | `src/reload/reload_share.c` | Grows the share of the module: `docs/intern/reload/reload_share.c.md`, *A share that a reload grows*. |
| `reload_give_back` | `src/reload/reload_share.c` | Gives the growth back: `docs/intern/reload/reload_share.c.md`, *Functions*. Nothing that lives was allocated from it. |
| `reload_make_record` | `src/reload/reload_record.c` | Makes the new record: `docs/intern/reload/reload_record.c.md`, *What the new record takes over*. |
| `reload_take_cursors` | `src/reload/reload_record.c` | Takes the ids and the share of the old record into the new one: `docs/intern/reload/reload_record.c.md`, *Functions*. |
| `reload_move_rows` | `src/reload/reload_rows.c` | Moves the rows: `docs/intern/reload/reload_rows.c.md`, *Functions*. |
| `reload_fail` | `src/reload/reload_fail.c` | Undoes a reload that failed: `docs/intern/reload/reload_fail.c.md`, *Functions*. |
| `reload_retire` | `src/bridge/bridge_reload.c` | Takes the systems of the old instance aside, for one module or a group: `docs/intern/bridge/bridge_reload.c.md`, *Functions*. |
| `reload_swap` | `src/bridge/bridge_reload.c` | Puts a new record in the place of its old: `docs/intern/bridge/bridge_reload.c.md`, *Functions*. |
| `reload_undo` | `src/reload/reload_fail.c` | Takes a new instance back out: `docs/intern/reload/reload_fail.c.md`, *Functions*. |
| `reload_set_move` | `src/reload/reload_rows.c` | Writes the move of one type: `docs/intern/reload/reload_rows.c.md`, *Functions*. |
| `reload_settle` | `src/reload/reload_settle.c` | Settles a reloaded module after the rows moved: `docs/intern/reload/reload_settle.c.md`. |
| `reload_refuse_move` | `src/reload/reload_rows.c` | Writes why the rows did not move: `docs/intern/reload/reload_rows.c.md`, *Functions*. |
| `reload_move_group` | `src/reload/reload_group_rows.c` | Moves the rows of a group as one: `docs/intern/reload/reload_group_rows.c.md`, *One move for the list*. |
| `reload_commit_group` | `src/reload/reload_group_rows.c` | Commits a group reload: `docs/intern/reload/reload_group_rows.c.md`, *The commit*. |
