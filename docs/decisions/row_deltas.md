# The rows of a delta

The question: what does a delta hold of a table whose values changed: each changed column whole, or only the rows that changed?
State: decided on 2026-12-21, by `docs/contributing/needs.md`: *8. Conclusion*.
It changes the delta of `docs/decisions/net_blocks.md`. The image, the apply and the checksum stay as they are.

## 0. Where it sits

A server sends a delta to each client after each step, since the image that the client holds.
Bridge-Unreal replicates the net world this way, as `FFastArraySerializer` of Unreal replicates the items of an array.
Today a delta holds each changed column whole, and each table whose rows changed whole.
So a world of 100000 rows where one value changes sends 100000 values of that column.

The cost of a delta grows with the size of the changed columns, not with the changed items. That fails the need Scalable.
A solution gives a delta that holds only the rows that changed, of each table and of each column.

## 1. The problem

- Bridge does not know which rows a system writes: *2. What is written*.
- The stamps of `track_changes` mark a column of a table, not a row.
- A destroy moves the last row into the gone row, and stamps no column. A spawn adds a row at the end.
- A delta follows a tick, and each client can follow another tick. So a row needs a tick, not a flag.
- An apply joins the delta and the image of the client. So that image must have each row that the delta does not hold.
- A delta of a table that the image of the client does not hold must be whole.

## 2. What is written

```text
docs/decisions/net_blocks.md, *7. Tailor*
  "A delta image names the tick of the image that it follows. It holds each column of a table whose stamp is at or after that tick."
docs/decisions/net_blocks.md, *7. Tailor*
  "A delta holds a whole table, its rows and each column, when its rows changed at or after that tick. A destroy moves the last row, so each column changes."
docs/decisions/net_blocks.md, *7. Tailor*
  "An apply joins a delta and the state of the world into a whole image, and applies it. So each check of a whole image checks a delta too."
docs/decisions/net_blocks.md, *7. Tailor*
  "A delta states the checksum of its world when it was taken. An apply refuses a join whose hash differs, with one line."
docs/decisions/change_detection.md, *1. The problem*
  "Bridge does not know which values a system writes. A system writes a column in place, with no call."
docs/decisions/change_detection.md, *4. The options*, C
  "Memory and a store for each row, also for a type that no query filters."
docs/extern/bridge.h.md, *bridge_take_image*
  "Bridge allocates nothing for a take, and the take changes nothing in the world."
Bridge-Unreal docs/usage/net.md, *The limits*
  "So the cost of a delta grows with the columns that change, and not with the items."
```

## 3. References

Each source below was read on 2026-12-21.

| Reference | What it does |
| --- | --- |
| Unreal 4.27, `FFastArraySerializer`: `Runtime/Engine/Classes/Engine/NetSerialization.h:294-316` | Game code calls `MarkItemDirty`, which gives the item a new `ReplicationKey`. The server keeps a map of ID to key for each connection. It compares the map with the array, and writes each changed or new item whole, and each deleted ID. |
| Unity Netcode for Entities, ghost snapshots: `research/src/unity_entities/netcode/package/Documentation~/ghost-snapshots.md:11-23` | Each field of each ghost goes by a mask and a delta, against the snapshot that the client acked last: `docs/decisions/net_blocks.md`, *3. References*. |
| Bevy 0.20, `ComponentTicks`: https://docs.rs/bevy/latest/bevy/ecs/component/struct.ComponentTicks.html | Each component of each entity keeps the tick of its last change, set by each mutable access. |
| Unity Entities, the change version of a chunk: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-filters.html | A version for each chunk and type, set by each system with write access. A chunk holds up to 128 entities. |

What the references teach:

- Each one sends by item or by a small group of items, never a whole column.
- Unreal and Unity Netcode compare the state of now with a state that the server keeps, and do not trust the writes alone.
- Unreal asks the game to mark each item. Bevy marks each access, at a store for each row.
- The compare of Unreal walks each item of the array, but writes only the changed ones.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: each changed column whole, and each table whose rows changed whole | No new memory. | The bytes grow with the rows of a changed column. | A delta of one changed value of a large table costs the table. |
| B. A tick for each row and column, set by each write of a system, as Bevy | Exact. | Bridge does not know the rows that a system writes. A module would mark each row, so the ABI and each module change. | A new contract for each module. |
| C. A tick for each row and column, set by a compare of the rows with a copy of the last take | Exact at each take. No change of a module or of the ABI. The compare walks only the columns whose stamps changed. | A second copy of the tables, and a tick for each row and column. | A delta that holds the changed rows, at the cost of one copy of the tables. |
| D. A delta against an image that the host gives back | No tick in Bridge. | The host keeps an image for each base, and the call changes. The compare walks the whole world at each take. | A new call, and memory for each connection. |
| E. C, with a tick for each group of 64 rows | Less memory for the ticks. | A change of one row sends 64 rows. | A delta that grows with the groups, not with the rows. |

## 5. Overlap

- The stamps of `track_changes` already tell which columns and tables changed since a tick. Option C reads them to skip each table that did not change.
- `col_hash` of `validate` hashes whole columns, for a check of debug. It cannot tell a row.
- The merge of `storage_delta.c` already joins a delta with the image of the client. It takes the rows of the client where the delta holds none.
- The checksum of each delta already refuses a join that differs from the state of the server. So a missed row gives a refusal, never another state.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | No: each changed column whole | Partly: a store for each write | Yes: a compare of the changed columns, at a take | No: a compare of the whole world | Yes |
| Scalable | No: grows with the columns | Yes | Yes: the bytes grow with the changed rows | Partly: the bytes yes, the compare no | Partly: grows with the groups |
| Future-proof | Yes | No: a new contract for each module | Yes | Partly | Yes |
| Modular | Yes | No | Yes: in storage alone | No: the host keeps the bases | Yes |
| Composable | Yes | No | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes | Yes |
| Minimal | Yes | No | Yes: no new call and no new key | No: a new call | Yes |
| Explicit | Yes | Yes | Yes: a delta states its rows | Yes | Yes |
| Portable | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes: the compare reads bytes in a fixed order | Yes | Yes |
| Control | Yes | No | Yes: the host chooses when to take, and only a take makes the marks | Yes | Yes |

## 7. Tailor

Each choice below refines option C, with the need it serves.

| Choice | Need |
| --- | --- |
| Each take first refreshes the marks. A second take of the same tick reads only what a write stamped after the first. | Explicit |
| Each write of a host runs `block_barrier`, which moves the tick. So that second refresh is a defence: no call writes inside one tick. | Explicit |
| The marks exist only with `track_changes`, and only after the first take. A world that takes no image holds none. | Control, Minimal |
| For each table with rows, the marks hold a copy of its entities and of each column at the last refresh. Each row of each has a tick. | Scalable |
| A refresh makes the marks of a table again only when a stamp of the table is at or after the last refresh. Else it walks no row of it. | Fast |
| A row whose bytes differ from the copy, or that is past the rows of the copy, takes the tick before the refresh. Each other row keeps its tick. | Deterministic |
| No change can come later than the tick before the refresh. A delta since an earlier take then holds the row, and a delta since this take leaves it out. | Explicit |
| The bit of a toggle is part of the row: a change of the bit alone marks the row of its column. | Explicit |
| When a table keeps its rows and its types, the refresh changes its marks in place, and allocates nothing. | Fast |
| The refresh reads only the columns with a stamp since the last refresh. | Scalable |
| A column with no stamp keeps its copy and its ticks, except at a row that takes another entity. | Scalable |
| Each write term of a system stamps its column in each table that the system matches. So each write of a system has a stamp. | Explicit |
| Each change stamps the column that it writes: a value, a toggle, a clone, a cleared reference and a resize. | Explicit |
| `bridge_write` of the host writes only by changes, so it stamps as a system does. The spans of a backend write only inside a system. | Explicit |
| A resize had no stamp, and a system can resize a list with no write term. It now stamps the column of the list. | Explicit |
| So a filter of changes and `bridge_read_changes` see a resize. A delta holds each list in its cells section, with or without the stamp. | Explicit |
| Only a write that no term allows has no stamp. `validate` names it. Without `validate`, no delta holds it, and the checksum refuses the apply. | Explicit |
| A destroy moves the last row with no stamp. So when a row takes another entity, the refresh compares its cell in each column. | Deterministic |
| A new table, or a table with other types, takes the tick before the refresh as its birth. Each of its rows is marked. | Deterministic |
| A delta holds a table whole when it was born at or after its `since`, since the image of the client may not hold it. | Explicit |
| Else a delta holds a part: the rows of now, then each run of rows whose entity has a tick at or after `since`. | Scalable |
| Then each column with a row of a tick at or after `since`, with each run of such rows. | Scalable |
| A run states its first row and its count. Then come the bits of a toggle, a byte for each row, and then the values. | Scalable |
| An apply builds each column of the part from the column of its image and the runs of the delta. | Explicit |
| A row past the rows of the image and in no run is 0. The checksum of the delta then refuses it. | Explicit |
| An apply refuses a run out of its order, a run over the run before it, and a run past the rows of the table. | Explicit |
| An apply refuses a part of a table that its image does not hold. | Explicit |
| Since a tick with no take, a delta can miss a row that changed, then changed back before the next take. The checksum then refuses it. | Explicit |
| So a host bases each delta on a block that it took. | Explicit |
| An apply of an image drops each mark. After a rollback, the next take marks each row again. | Deterministic |
| An allocation that fails in a refresh drops each mark, and the take gives -1 with one line. | Deterministic |
| The section 6 holds the cells that no table holds: those of a direct-indexed type, and the list cells of a type. It went whole in each delta. | Scalable |
| So each such slot has a mark too: a copy of each holder up to `high`, and a tick for each holder. | Scalable |
| Each slot has a stamp. A give or a take of a direct-indexed type, and each write term of a system on it, stamp its cells. | Explicit |
| A value that the host writes, a clone and a cleared reference stamp it as they stamp a column. | Explicit |
| A resize, an attach, a detach and a destroy write the list cells only through 2 functions. Both stamp the list cells of the type. | Explicit |
| The host reads cells only through `const` pointers, so no write of the host has no stamp. | Explicit |
| The refresh reads only the slots with a stamp since the last refresh. When `high` grows, it reads only the new holders of the other slots. | Scalable |
| In a delta, a slot holds only the runs of its holders with a tick at or after `since`, as in the section 5. | Scalable |
| A slot goes whole when its mark is too new for `since`, or when its holders differ. An apply joins the runs with its cells. | Explicit |
| The walk of the section 6 depends on the layout of the types. The refresh keeps a sum of that layout, and the tick of its last change. | Deterministic |
| When it changed at or after `since`, the delta holds the section 6 whole, so the apply needs no type that its image lacks. | Explicit |
| The section 8 holds each block of the heap, with the items of the lists, and each share of a module. It went whole in each delta. | Scalable |
| So the heap has a mark too: a copy of its blocks, with a tick for each block and for the gap before it. | Scalable |
| The heap counts each edit of its list. The refresh walks the list only when the count changed, as `heap_take` moves the list. | Fast |
| A system writes the items of a list only through a write term on its type. So that term stamps the items, also with no matched table. | Explicit |
| A give, a copy and a resize of a list stamp its items too. A block can come back with the same place and length. | Explicit |
| The refresh compares only the blocks of a type with such a stamp. A mark for each block would cost each write of an item. | Fast |
| In a delta, the heap holds each changed block, and each block after a changed gap, with the place of the block before it. | Scalable |
| The apply removes the blocks of its image between those 2 places, since the world holds no block there. | Explicit |
| The rows of all tables of a delta must not pass the `high` of its index. So a short delta cannot ask for a large join. | Explicit |
| An entry costs 8 bytes more than a block of the whole form. When the part is not smaller, the delta holds the blocks whole. | Fast |
| The section 8 holds the list of gaps of each region whole. The count of gaps follows the layout of the regions, not the count of entities. | Scalable |
| Its heap part holds 1 entry for each changed block, and for each block after a changed gap. So its count of entries follows the changes, not the world. | Scalable |
| The section 3 sent pages of 1024 entries, so 1 destroy sent 12 KiB or more. A page now holds 64 entries, one word of its bits. | Scalable |
| When its changed pages would cost as much as the index, a delta holds the index whole. | Fast |
| Each write of the index stamps its page. So a delta holds only the pages with a stamp at or after `since`. | Scalable |
| Past the head of the section, 16 bytes, it holds no byte of the index but those pages. | Scalable |
| The apply refuses a share of a delta that differs from its image, so a join never reads its base out of step. | Explicit |
| Any code of a module can write its shares, and no term names them. No stamp is possible, so each refresh compares their bytes in use. | Explicit |
| That cost grows with the bytes in use of the arena, not with the heap or the world. A delta holds only the chunks of 64 bytes that changed. | Scalable |
| When the layout of the shares changed at or after `since`, the delta holds them whole. | Explicit |
| The section 9 holds the ids that each module holds ready to spawn, 8 bytes each. It went whole in each delta. | Scalable |
| A refill drops the used ids at the front of the block and adds new ids at the back. So the ids added since `since` are a tail of the block. | Explicit |
| Each refill that adds ids logs its tick in a ring of 16. A delta holds only the tail, and the join takes the head from the back of its image. | Scalable |
| A refill that gives ids back, a restore, or a ring that lost an entry of the tail sends the block whole. | Explicit |
| The join refuses a tail longer than the block, or a head longer than the block of its image. | Explicit |
| The section 7 holds the pool of references and the heads of each entity. It went whole in each delta. | Scalable |
| After a load, only 2 functions write the pool or its heads. They stamp each entry that they write, and the page of its heads. | Explicit |
| A delta holds each run of entries and each page of 64 heads with a stamp at or after `since`. | Scalable |
| When those parts cost as much as the whole section, the delta holds it whole. | Fast |
| The join gives 0 heads to each entity past the index of its image. Such an entity has no entry, or its page has a stamp. | Explicit |
| A field of kind keep has no entry in the pool. Its value is a cell of its component, so a delta carries it with the rows of the section 5. | Explicit |
| A barrier took and added again each entry of each changed holder, which stamped them. It now keeps the entries whose fields did not change. | Scalable |
| An apply gives each stamp of the references the tick before the image, as for the pages of the index. | Deterministic |
| The image, the checksum and the format of each other section of a delta stay as they are. | Minimal |

`IMAGE_VERSION`, `BRIDGE_ABI` and `BRIDGE_HOST_ABI` stay 1, as each version before a release does. No call and no struct of the API changes.
A take now allocates the marks, and changes them. It still changes nothing in the world: the marks are not state of the world, and no image holds them.

In CPU, a refresh costs the rows of each column with a stamp since the last refresh. A table whose rows moved costs its entities too.
A column with no stamp costs nothing. So the cost of a take grows with the written columns, not with the world.

The section 6 costs the same: only the slots with a stamp since the last refresh. So CPU grows with the written columns and slots.
The heap costs its blocks only when its list changed, and the bytes of the stamped lists. The shares cost their bytes in use.
The section 3 reads a tick of 4 bytes for each 64 entities. That grows with the world, but by 1 byte for each 16 entities.

The section 7 reads the same for its heads, and a tick for each entry of its pool. The section 9 reads at most 16 ticks for each module.

In memory, the marks hold a second copy of each column that a table keeps. Each row adds a toggle byte and a tick of 4 bytes.
The entities of a table cost 12 bytes for each row. So N rows with a column of S bytes cost at most N * (S + 17) bytes.
A table whose rows or types change takes a new block. During that refresh, both blocks exist.

The marks of the section 6 hold a copy of each of its slots, with a tick of 4 bytes for each holder.
The marks of the section 8 hold a copy of the heap and of the arena. They add 32 bytes for each block, and a tick for each 64 bytes of the arena.

The bytes of a delta in the drift world: 1600 entities, 750 holders of each optional type, 750 references, 1600 spawn ids.
The spawn case also loads an idle module with 256 ids. "Before" is the delta before this change.

| Section | Edit | Delta after | Before |
| --- | --- | --- | --- |
| 3 index | no destroy (1 row toggled) | 16 | 25144 |
| 3 index | 1 row destroyed | 1600 | 25144 |
| 3 index | each of 750 rows destroyed (goes whole) | 19024 | 25144 |
| 5 rows | 1 row written | 24 | 3000 (the column) |
| 5 rows | each row written | 3016 | 3000 |
| 5 rows | 1 row toggled / 1 row destroyed | 32 / 40 | the column |
| 6 cells | no edit (heads only) | 72 | 37664 |
| 6 cells | 1 list cell changed | 88 | 37664 |
| 6 cells | each list cell changed | 12072 | 37664 |
| 6 cells | 1 direct cell written | 96 | 37664 |
| 6 cells | each direct cell written | 18072 | 37664 |
| 7 references | no ref change | 24 | 48840 |
| 7 references | 1 ref changed | 584 | 48840 |
| 7 references | each of 750 refs changed (still in parts) | 36512 | 48840 |
| 7 references | 1 keep ref changed (its row: 6200 bytes in section 5) | 24 | 48840 |
| 7 references | 1 keep ref of a holder whose Tie names 1 target twice | 24 | 48872 |
| 8 heap | no edit | 88 | 30064 |
| 8 heap | 1 list written | 136 | 30064 |
| 8 heap | each list written (goes whole) | 30080 | 30064 |
| 8 heap | 1 list cell changed (the cell case) | 184 | 30104 |
| 8 heap | each list cell changed (goes whole) | 30120 | 30104 |
| 9 module ids | a frame with no spawn | 48 | 12840 |
| 9 module ids | 1 spawn, next to an idle module | 112 | 14928 |
| 9 module ids | 17 refills since `since` (the block goes whole) | 12888 | 14928 |

For Minimal, the marks are the least state that finds a changed row with no mark of each write, as option B needs.
They exist only with `track_changes`, and only after the first take. Option E cuts only the ticks, not the copy.

| Part | What it needs |
| --- | --- |
| Bridge-Host | No change: the net part binds the same calls. |
| Bridge-Unreal | A new pin of Bridge. Its delta then grows with the changed rows. |

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: it fails the need Scalable. |
| B | A contract that lets a module state the rows that it writes, for another need. |
| D | A host that already keeps an image of each base, and needs no marks in Bridge. |
| E | A case where the ticks of the rows dominate the memory of the marks. |
