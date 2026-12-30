# src/reload/reload.h

This header gives what the steps of a reload share: the reload in progress, and the functions of the steps.
`docs/intern/bridge/bridge_reload.c.md`, *The steps of a reload*, tells their order.
It includes `src/module/module.h`.

## Types

### reload_taken_t

What a record gave out until now. `reload_get_taken` reads it, and `src/reload/reload_return.c` puts it back.

| Field | Content |
| --- | --- |
| `ids` | How many ids of its block it gave: `id_next`. |
| `next`, `at`, `left` | Where `alloc` takes its next bytes: `own_next`, `arena_at` and `arena_left`. |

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
| `ended` | That the old instance is shut down and destroyed. A reload that fails after that stops the module. |
| `kept` | That the `shutdown` of the old instance took bytes of the persistent arena, beside the new instance. |
| `types_from` | In the first reload of a list: how many types the world had before the first new instance started. |
| `err` | Why the reload failed. |

### reload_rows_t

The moves of a reload, while they are made.

| Field | Content |
| --- | --- |
| `moves`, `total` | 1 move for each type that replaces another. |
| `whole` | By move, the run that is the whole value. |
| `moving` | The moves as storage opened them, or null. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `reload_refuse` | `src/reload/reload_check.c` | Says why a module is not reloaded: `docs/intern/reload/reload_check.c.md`, *Functions*. |
| `reload_check_twice` | `src/reload/reload_order.c` | Refuses a group that names a module twice: `docs/intern/reload/reload_order.c.md`, *A module named twice*. |
| `reload_apply_waiting` | `src/reload/reload_waiting.c` | Applies what waits before the reload: `docs/intern/reload/reload_waiting.c.md`. |
| `reload_lead` | `src/reload/reload_lead.c` | Puts the finders of a type after its declarers: `docs/intern/reload/reload_lead.c.md`, *The order*. |
| `reload_reach` | `src/reload/reload_lead.c` | Gives a level to each type below others: `docs/intern/reload/reload_lead.c.md`, *Functions*. |
| `reload_check_left` | `src/reload/reload_left.c` | Refuses a type that would keep an old layout: `docs/intern/reload/reload_left.c.md`. |
| `reload_check_stop` | `src/reload/reload_check.c` | Checks if the world is stopped for another module: `docs/intern/reload/reload_check.c.md`, *Functions*. |
| `reload_check` | `src/reload/reload_check.c` | Checks a reload: `docs/intern/reload/reload_check.c.md`, *Functions*. |
| `reload_grow_shares` | `src/reload/reload_share.c` | Grows the share of each member: `docs/intern/reload/reload_share.c.md`, *A share that a reload grows*. |
| `reload_give_back` | `src/reload/reload_share.c` | Gives the growth back: `docs/intern/reload/reload_share.c.md`, *Functions*. Nothing that lives was allocated from it. |
| `reload_make_record` | `src/reload/reload_record.c` | Makes the new record: `docs/intern/reload/reload_record.c.md`, *What the new record takes over*. |
| `reload_take_cursors` | `src/reload/reload_record.c` | Takes the ids and the share of the old record into the new one: `docs/intern/reload/reload_record.c.md`, *Functions*. |
| `reload_move_rows` | `src/reload/reload_rows.c` | Moves the rows, for one module or a list: `docs/intern/reload/reload_rows.c.md`, *Functions*. |
| `reload_fail` | `src/reload/reload_fail.c` | Undoes a reload that failed: `docs/intern/reload/reload_fail.c.md`, *Functions*. |
| `reload_retire` | `src/bridge/bridge_reload.c` | Takes the systems of the old instance aside, for one module or a group: `docs/intern/bridge/bridge_reload.c.md`, *Functions*. |
| `reload_swap` | `src/bridge/bridge_reload.c` | Puts a new record in the place of its old: `docs/intern/bridge/bridge_reload.c.md`, *Functions*. |
| `reload_undo` | `src/reload/reload_fail.c` | Takes a new instance back out: `docs/intern/reload/reload_fail.c.md`, *Functions*. |
| `reload_settle` | `src/reload/reload_settle.c` | Settles a reloaded module after the rows moved: `docs/intern/reload/reload_settle.c.md`. |
| `reload_undo_member` | `src/reload/reload_fail.c` | Takes a new instance of a list back out: `docs/intern/reload/reload_fail.c.md`, *Functions*. |
| `reload_moves_here` | `src/reload/reload_moves.c` | Tells which module of a list moves a type: `docs/intern/reload/reload_moves.c.md`, *One move for the list*. |
| `reload_open_rows` | `src/reload/reload_moves.c` | Opens the moves of a list: `docs/intern/reload/reload_moves.c.md`, *Functions*. |
| `reload_refuse_move` | `src/reload/reload_moves.c` | Writes why the rows did not move: `docs/intern/reload/reload_moves.c.md`, *Functions*. |
| `reload_note_types` | `src/reload/reload_recheck.c` | Notes the world before the first new instance starts: `docs/intern/reload/reload_recheck.c.md`. |
| `reload_check_ended` | `src/reload/reload_recheck.c` | Checks the types again after the old instances ended: `docs/intern/reload/reload_recheck.c.md`. |
| `reload_blame_end` | `src/reload/reload_recheck.c` | Writes that a change of the shutdown is the cause: `docs/intern/reload/reload_recheck.c.md`, *Functions*. |
| `reload_end_old` | `src/reload/reload_end.c` | Ends an old instance: `docs/intern/reload/reload_end.c.md`, *Functions*. |
| `reload_end_olds` | `src/reload/reload_end.c` | Ends each old instance of a list: `docs/intern/reload/reload_end.c.md`, *Functions*. |
| `reload_get_taken` | `src/reload/reload_return.c` | Reads what a record gave out until now. |
| `reload_return_cursors` | `src/reload/reload_return.c` | Gives the ids and the share back to the old record: `docs/intern/reload/reload_return.c.md`. |
