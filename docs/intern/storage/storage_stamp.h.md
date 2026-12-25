# src/storage/storage_stamp.h

This header reads and writes the marks of the columns: `stamps` of `docs/intern/storage/storage_inside.h.md`.
`stamps` has the shape of `columns`, and is null while `track_changes` is off. Each function then does nothing.

## Functions

| Function | Result |
| --- | --- |
| `get_stamp` | Where the number of the column of type `id` in table `t` is. |
| `forget_marks` | Clears the hashes of table `t`, and gives its numbers `get_old_stamp`, when storage makes, frees or keeps it. The table is dirty then, so the next publish writes its row stamp. |
| `stamp_column` | Gives number `number` to the column of type `id` in table `t`. |
| `stamp_type` | Gives the number to the column of `type`: in the table of its set for a sparse set, else in table `t`. Marks no singleton, and no sparse set without a row, since its table is 0. A system whose term may write such a set comes here. For a direct-indexed type, it stamps the slot of its cells: `docs/intern/storage/storage_page.h.md`. For a type with lists, it stamps its items. |
| `stamp_later` | Gives the column of type `id` in table `to` the number of table `from`, when it is later. A row that moves carries its change. |
