# The net blocks

The question: how does a host take the state of a world, bring it back, compare it with a peer and read what changed?
State: decided on 2026-12-13, by `docs/contributing/needs.md`: *8. Conclusion*.
The owner approved item N1 of the coverage list: the networking blocks snapshot, delta, apply and checksum, with their host calls.

## 0. Where it sits

The net part of Bridge-Host runs a game on several machines, by lockstep or by a server that owns the state.
Lockstep compares a checksum of each world after a step. A client that predicts rolls its world back to a step of the server, then runs again.
A server sends only what changed since the state that a client acked.
Bridge gives none of this now: a host reads tables and cells, and writes as a module.

A solution gives four blocks to each host of Bridge: an image, a delta image, an apply and a checksum.
It also gives the columns that changed since a tick, so a server reads only those.

## 1. The problem

- A restore must give the same runs after it as after the step it saved, by the need Deterministic.
- The next ids come from the free list of the index and from the spawn block of each module, so their order is state.
- The order of the rows of a table, of the tables of a match and of the holders of a target is state too.
- Some state is derived: the second index of a sparse set, the hash of the sets, the toggle counts and the spans.
- Each module can hold changes in its queue between phases, after the last pass of the observers.
- A world holds pointers of the host process, and a type id depends on the order of the loads.
- `bridge_write` runs a barrier: its observers fire, and the ticks grow. So a write cannot bring a state back.
- The change stamps mark columns, not rows. A destroy and a detach mark nothing, and a singleton is never stamped.
- A checksum must be equal on each machine with the same state, so it can read no address and no unused byte.

## 2. What is written

```text
Bridge-Host docs/decisions/net.md, *7. Tailor*, The images
  "Bridge gives the mechanism: a full image, a delta image since a stated barrier, and the apply of one image, all or nothing. Each image is sized by a query, into a buffer of the caller."
Bridge-Host docs/decisions/net.md, *7. Tailor*, Lockstep: the check
  "The host gives the checksum of Bridge after each step."
Bridge-Host docs/decisions/net.md, *7. Tailor*, Replication: the delta
  "Only the changed columns of Bridge."
docs/extern/bridge_abi.h.md, *The state of a module*
  "A module keeps its state in the world: in components, singletons and its share of the persistent arena."
docs/extern/bridge_abi.h.md, *Rules*
  "Do not rely on the order of the rows and the spans: it changes when entities come and go."
docs/extern/bridge.h.md, *Reading the world*
  "A tool of the host reads the world between two phases: a save, an inspector or the net."
docs/contributing/needs.md, *Deterministic*
  "No result depends on the time, on the order of the threads or on an address of memory."
```

## 3. References

Each source below was read on 2026-12-13.

| Reference | What it does |
| --- | --- |
| GGPO, `GGPOSessionCallbacks`: https://github.com/pond3r/ggpo/blob/master/src/include/ggponet.h | The game copies "the entire contents of the current game state" into a buffer, and may give a checksum. A rollback loads such a buffer. A sync test runs each frame twice, and stops when the checksums differ. |
| Unity Entities, `SerializeUtility.SerializeWorld`: `research/src/unity_entities/entities/package/Unity.Entities/Serialization/SerializeUtility.cs:592,739-792` | A binary image of the chunks, of format version 78, with a table of types by stable hash. An unknown hash throws. |
| Unity Netcode for Entities, ghost snapshots: `research/src/unity_entities/netcode/package/Documentation~/ghost-snapshots.md:11-23` | The server sends a change mask and a delta of each field, against the last snapshot that the client acked. |
| EnTT, `snapshot` and `continuous_loader`: `research/src/entt/docs/md/entity.md:1090-1311` | A full snapshot keeps the ids. The continuous loader maps remote ids to local ones. The format is the archive of the user. |
| Bevy, `DynamicWorld`: `research/scratch/bevy/crates/bevy_world_serialization/src/dynamic_world.rs:25-30` | Each value goes through reflection, and the write remaps the entities. It is a scene, not a fast image. |
| flecs v4, `research/scratch_flecs/docs/MigrationGuide.md:504-505` | "The snapshot feature has been removed from v4." The JSON of a world stays. |

What the references teach:

- A rollback needs the whole state, as GGPO states. A part of the state left out makes the runs after a load differ.
- A binary image ties itself to a version and to a table of types, and refuses one it does not know.
- A delta against an acked state is the work of the net part. Bridge gives only what changed.
- A change mask of each field, as Unity Netcode sends, is finer than a column. *8. Conclusion* tells when a stamp of a row or a field comes back.
- An image that remaps ids, or goes through reflection, is a save or a scene, not a rollback.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: the host builds a state from the reads, and brings it back with `bridge_write` and `bridge_spawn_at` | No new call. | The free list, the row order, the order of holders, the spawn blocks, the arena and the ticks do not come back. A write fires the observers. | No exact restore, so no rollback and no lockstep check. |
| B. A logical image by entity and type name, as the save part, EnTT and Bevy do | It survives a change of the layout. | The rows and ids come back in another order, so the runs after it differ. Each value goes through a description. | A save, not a rollback. |
| C. A copy of each memory of the world, at its full budget | The fastest take. | It copies the budget, not the use. It holds host pointers and unused bytes, so its checksum differs between machines. | A restore in one process, with no checksum to compare. |
| D. A stated image of the state that a restore needs: sized by use, with offsets and no pointers, in a fixed order | An exact restore. Equal states give equal bytes on each machine, so the checksum is the hash of the image. | One writer and one reader for each part of the state. It ties itself to the loaded modules and to the version of Bridge. | Rollback, lockstep checks and keyframes, from one format. |
| E. Copy-on-write pages of the memories, through the protection of the pages | A take costs only the pages that changed. | It depends on the platform and on addresses, and a fault on each first write. | A fast restore on some platforms, with no checksum. |

## 5. Overlap

- `bridge_read_column`, `bridge_read_cells` and `bridge_list_tables` stay the reads of a save and an inspector. An image does not replace them.
- The save part of Bridge-Host writes values by field name, so an old save loads into a new version. An image answers another question: an exact state of one version.
- The change stamps of `track_changes` already mark each column of each table with a tick. The changed reads and the delta use them.
- `hash_fnv1a` of `src/hash.h` already gives a hash that is equal on each platform. The checksum uses it.
- The hashes of `validate` exist only while it is on, and cover only columns and cells. The checksum does not use them.
- `bridge_write` stays the one edit of a host. An apply is not an edit: it brings a whole state back.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | No: a barrier for each write | No: each value through a description | Yes | Yes: a copy of the bytes in use, and a delta of the parts that changed | Yes |
| Scalable | Partly | Partly | No: each take copies the budget | Yes: the image grows with the use | Yes |
| Future-proof | No | Yes | No | Yes: a version in each image | No |
| Modular | Yes | Yes | Yes | Yes: the host owns each buffer, and the net part owns the chain | Yes |
| Composable | No | Partly | Partly | Yes: a full image and its deltas compose in order | Partly |
| Extensible | No | Yes | No | Yes: a new part of the state is a new section | No |
| Minimal | Yes | No: a second save format | Yes | Yes: one format for the image, the delta and the checksum | No |
| Explicit | No | Partly | No | Yes: an apply checks each byte first, and refuses with one line | No |
| Portable | Yes | Yes | Yes | Yes | No |
| Deterministic | No | No | No: unused bytes and pointers | Yes | No |
| Control | Partly | Yes | No | Yes: the host gives the buffer and chooses when to take | Partly |

This table scores each choice that *8. Conclusion* rejects in place of a choice of *7. Tailor*, by the need that decides it.

| Choice | Need | How it meets the need |
| --- | --- | --- |
| An apply that maps the ids of the image to the ids of the world | Deterministic | No: the layout of a block and the fold walk the types in id order, so another order of ids gives other runs. |
| Ids in the order of the names, the same in each world | Fast | No: each declare moves each table to its new layout. The seed gives the ids back with no move. |
| A tick for each block of the heap | Minimal | No: each block keeps one more tick, and a delta needs a list of the changed blocks. A delta holds the heap whole in one copy. |
| A stamp for each row or each field, as the change mask of Unity Netcode | Fast, Minimal | No: each write stamps each row or field that it changes, and each row keeps a mask. A column takes one stamp for each run of a system. |

## 7. Tailor

Each choice below refines option D, with the need it serves.

| Choice | Need |
| --- | --- |
| A host takes an image, applies one or reads the checksum only between two phases. The call is refused from the sink and while a call of the world runs on another thread. It is also refused from a thread other than that of a pinned module. | Deterministic |
| A stopped world refuses a take and an apply, so an image holds no stop. | Minimal |
| An image holds each part of the state that a restore needs, and nothing that Bridge can derive. | Minimal |
| It holds the entity index up to `high`, the free list, the held rows and the spare ids of each range. | Deterministic |
| It holds each table: its set, its rows in their order, its columns, its toggle bits and its place in the list of empty tables. | Deterministic |
| It holds the sparse sets, the cells of each direct-indexed type, the singletons and the bits of the given cells. | Deterministic |
| It holds the pool of the references with its free entries, and the heads of both lists of each index. A list puts a new entry at its head. So no order of holders gives the pool back. | Deterministic |
| It holds the husks and the heap of the lists. It holds the persistent arena with the share of each module. | Deterministic |
| It holds, for each module and each worker, its spawn block, its queue with its marks and its failures. It holds whether each stopped, and whether each is in the work list. | Deterministic |
| A queue can hold the changes of the last pass of the observers between two phases, so it is state. | Deterministic |
| For each system, it holds its switch, its failures and the tick of its last run. No trigger waits between two phases. | Deterministic |
| It holds the order of the tables of each match, the messages of the last call, the ticks and the count of barriers. It holds the asks for the end and for the phase again. | Deterministic |
| It holds the free space of the column region, of the arena and of the heap, so each next block lands where it would have. An apply makes room for the gaps of the image. | Deterministic |
| An apply derives the rest: the second index of each set, the hash of the sets, the toggle counts, the shared index and each span. | Minimal |
| A take writes only the rows in use, masks the toggle bits past the last row, and zeroes the pad bytes of queues and messages. So equal states give equal bytes. | Deterministic |
| An image names a type by its storage id, in a change of a queue too. It holds no pointer. | Deterministic |
| A storage id depends on history: a declare takes the first free id, and an unload moves the last type into the hole. The slot of a set does too. | Explicit |
| The image starts with a header: a magic, its version, its kind, its tick, the count of its sections and its length. | Explicit |
| A manifest follows the header. It holds the identity of each module in load order, and each type by storage id with its name, fingerprint and slot. It holds the full name of each system in the order of the world. | Explicit |
| The header also holds a hash of the shape of the world. The shape is what a peer must share. That is the modules, the types, the systems as a set and the budget. It is also the knobs that change runs, the phases, and the names and pairs of `[order]`. | Explicit |
| A peer that joins creates its world and seeds it from the manifest of an image. It then loads the modules in the order of the manifest, and applies the image. | Deterministic, Composable |
| The seed keeps the storage id and the slot of each name of the manifest. A declare of that name takes them when they are free. Any other declare takes the first free id, and the apply then refuses the image. | Deterministic |
| An apply puts the cells and the list record of each type at the places of the image. It takes the gaps of the column region too. | Deterministic |
| An apply puts the systems in the order of the manifest, since that order sets the order of the jobs of a level. It refuses a world whose systems differ. | Deterministic |
| A world loaded in its own order, with no seed, can hold other ids. The apply refuses it with a line that names the first type at another id. | Explicit |
| The sections follow in a fixed order, each with its length. Each number is little-endian, as on each target of Bridge. | Portable |
| An image holds the bytes in use, never a budget. So it holds the rows of each table, the used part of the heap and the used part of each share. | Scalable |
| A query gives the size of an image, and the call writes it into a buffer of the host only when the whole image fits. Bridge allocates nothing for it. | Control, Fast |
| A delta image names the tick of the image that it follows. It holds each column of a table whose stamp is at or after that tick. | Fast |
| A delta holds a whole table, its rows and each column, when its rows changed at or after that tick. A destroy moves the last row, so each column changes. | Explicit |
| Each table keeps a tick of its rows for that, which each spawn, move, destroy and detach sets. | Explicit |
| A delta holds each page of 1024 entries of the index that changed at or after that tick. Each page keeps a tick. | Fast |
| An apply sets the tick of each page to the tick before the image. A delta since that apply then holds no page that did not change. | Fast |
| A delta holds each other section whole: the list of tables, free space, references, heap, arena, cells, modules, systems and messages. | Minimal |
| A tick is after another by the rule of the change ticks, so a delta works across the wrap of 32 bits. | Deterministic |
| A delta needs `track_changes`. Without it, the take of a delta is refused with one line. | Explicit |
| An apply checks the whole image first: its version, its length, the shape of the world and the bounds of each section. | Explicit |
| Then it writes the image and checks that the world agrees. It checks the tables, the index, the sets, the references, the lists, the queues and the shared memory. | Explicit |
| An apply of a delta also checks that the last change of the world was the apply of the image that the delta follows. | Explicit |
| For that check, a world keeps the hash of its state after each apply. A delta needs that hash and the tick of its image. | Explicit |
| An apply joins a delta and the state of the world into a whole image, and applies it. So each check of a whole image checks a delta too. | Minimal |
| A delta states the checksum of its world when it was taken. An apply refuses a join whose hash differs, with one line. | Explicit |
| So a delta of another world, and a delta that misses a write, are each refused, never applied. | Deterministic |
| A write outside the access of its system has no stamp, so a delta leaves it out, and the apply refuses that delta. `validate` names such a write. | Explicit |
| A delta must be taken after its `since`. An apply moves the tick of the world to the tick of the delta, so another delta of the same `since` is then refused. | Explicit |
| That refuses an older delta of the same tick, and a delta of a world that applied an older image before the take. | Deterministic |
| The sender keeps no hash of its past states, so a delta states no hash of its base. The checksum of the target and the follow check cover a wrong base. | Minimal |
| An apply that fails changes nothing, and gives one line that names the first fault. | Explicit |
| An apply takes a copy of the world before it writes, and refuses with no write when it has no memory for the copy. | Deterministic |
| When the check after the write refuses, also when it has no memory, the apply puts the copy back. So a refused apply changes nothing. | Deterministic |
| An apply fires no observer, counts no barrier and stamps no column. The world takes the ticks and the barriers of the image. | Deterministic |
| After an apply, each system and observer writes its spans again at its next run. | Deterministic |
| The checksum is FNV-1a of 64 bits over the sections of the full image that the world would give now. It needs no buffer. | Minimal, Portable |
| Two worlds of one version, one shape and one state give one checksum on each machine. A host compares the checksums of peers. | Deterministic |
| The checksum leaves out the header, so it does not depend on the kind or the length of a buffer. | Explicit |
| A changed read lists each column of each table whose stamp is at or after a tick, by table id and then by type. A call of its own gives the tick of the world now. | Fast, Explicit |
| A changed read also lists each table whose rows changed at or after that tick, and a table that lost its last row. It lists each singleton and direct-indexed type at each call, since no stamp marks them. | Explicit |
| It lists a sparse set only when its column or its rows changed at or after that tick. It never lists a message type: a host reads the messages with `bridge_read_messages`. | Explicit |
| A changed read needs `track_changes`, and gives -1 without it. | Explicit |
| An image holds no private memory of a module, since the state of a module lives in the world. A native module that keeps state in a global breaks a rollback. | Minimal |
| An image is not a save format: a new version of Bridge or another shape refuses it. The save part of Bridge-Host keeps its format by field name. | Explicit |
| An image of one shape can go to another machine with the same deployment, as a keyframe for a peer that joins. | Composable |

`BRIDGE_ABI`, `BRIDGE_HOST_ABI` and `BACKEND_ABI` stay 1. The new calls add to the host API, and no struct of v0.17.0 changes.
A table keeps one more tick for its rows, and the index keeps one tick for each page of 1024 entries. They exist only with `track_changes`.
A take costs one copy of the state in use, and a checksum costs one pass over the same bytes.

| Part | What it needs |
| --- | --- |
| Bridge-Host | The net part binds the take, the apply, the checksum and the changed read. It keeps the chain of images and the buffers. |
| BB-Native and BB-Wasm | No change: an image holds no part of an instance. |

The work comes in this order: the record, then the changed read, then the full image with its apply and the checksum, then the delta.

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: it cannot bring the order of the ids back. |
| B | A need to move an image across versions of Bridge. The save part of Bridge-Host already does that. |
| C | A host that needs only a restore in one process, and a case that shows the take of D as its cost. |
| E | A platform where the protection of the pages is cheap and stated, and a checksum that does not need the bytes. |
| An apply that maps the ids of the image to the ids of the world | Never, by Deterministic: the layout of a block and the fold walk the types in id order, so another order of ids gives other runs. |
| Ids in the order of the names, the same in each world | By Fast, a case where the seed cannot give the ids back. Each declare would then move each table to its new layout. |
| A tick for each block of the heap | By Minimal, a case where the heap dominates the size of a delta. |
| A stamp for each row or each field, as the change mask of Unity Netcode | By Fast and Minimal, a case where the columns in which few rows change dominate the size of a delta. |
