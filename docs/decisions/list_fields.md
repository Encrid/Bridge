# List fields

The question: how does a component hold a typed list of any length, and who frees the bytes of a list or a string?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. It is item D1 of the coverage list, with its fault 1.

## 0. Where it sits

A game keeps lists in components: the slots of an inventory, the points of a path, the name of a thing.
Today a component holds a fixed array, or a `bridge_text_t` whose bytes a module took with `alloc`.
The arena never frees those bytes, so each string that changes leaks until its module unloads.
A list of any length has no type at all: a module keeps an offset, and no reader knows the type behind it.

A solution gives a field of a stated element type. It has a room in the row, and more room in an arena that frees.
It matters now: a save, a clone, a reload and an editor each need to know what a list holds and who owns its bytes.

## 1. The problem

- A list longer than a fixed array has no field. Its elements have no type that `describe`, a reload or the host can read.
- `alloc` only takes bytes. A string that changes takes new bytes, and the old ones stay until the unload: fault 1.
- Two rows can name the same bytes, so no part of the world knows when bytes are free.
- After an unload, the share of a module stays while a row keeps a string in it. Thus a share depends on rows that it does not own.
- A clone copies the offset of a string, so two entities share its bytes.
- A system writes a column in place, between barriers. Bridge sees no old value of such a write.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *alloc*
  "Nothing frees the bytes while the module is loaded."
  "A longer string needs a new alloc, and the old bytes stay unused."
docs/extern/bridge.h.md, *The reservations*
  "At an unload, the share of the module goes back to the arena, unless a row that stays holds a string in it."
docs/extern/bridge.h.md, *bridge_alloc*
  "The host never writes the shared memory itself: Bridge copies the bytes, and a write attaches the text."
docs/decisions/clone.md, *7. Tailor*
  "A table and a toggle: The value is copied. A row of a toggle keeps its bit: on or off."
```

## 3. References

Each link was read on 2026-12-11.

| Reference | The list | Its room | Who frees |
| --- | --- | --- | --- |
| Unity Entities 1.3, dynamic buffers: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/components-buffer-introducing.html | `DynamicBuffer<T>`, a component of elements | "By default, the capacity defaults to the number of elements that fit within 128 bytes." | The buffer |
| Unity Entities 1.3, the capacity: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/components-buffer-set-capacity.html | - | "Unity allocates memory outside the chunk and copies the dynamic buffer data to an array outside of the chunk." | "If Unity moves dynamic buffer data outside of a chunk, it never moves the data back into the chunk." |
| flecs v4.2, the hooks of a type: https://www.flecs.dev/flecs/structecs__type__hooks__t.html | A component with `ctor`, `dtor`, `copy` and `move` | The type's own | `on_remove` "is invoked after the observers are invoked, and before the destructor is invoked." |
| Bevy, `Component`: https://docs.rs/bevy/latest/bevy/ecs/component/trait.Component.html | A field of type `Vec<T>` | The heap | The drop of the value. A clone follows `ComponentCloneBehavior`. |

What the references teach:

- Each one ties the bytes of a list to the value that holds it. A remove frees them, and a copy copies them.
- Unity keeps a room in the row, and moves the list out of the row when it outgrows that room. It never moves the list back.
- flecs frees after the observers ran, so an observer reads the value that goes.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: `alloc`, and offsets in `bridge_text_t` | No change. | Fault 1. A list has no type. A share stays for rows that it does not own. | Strings that leak until the unload, and lists that no reader can type. |
| B. A list field, and an entry `free` for the module | The module frees what it took. | A forgotten `free` leaks. A save, a clone and a reload cannot tell which bytes are live. | Typed lists, with two rules of ownership: the module's and the field's. |
| C. A list field that owns its bytes, in a heap that frees, for strings too | One owner for each byte. Bridge frees on an overwrite, a detach and a destroy. A clone copies the bytes. | Bridge must see each change of the bytes of a list. | Typed lists and strings that a save, a clone, a reload and an editor read, and no leak. |
| D. Lists as components of their own, as Unity's buffers | One list for each entity and type. | Two lists of one type on one entity need two types. A list in a struct has no place. | One list for each type on an entity, and none inside a struct. |

## 5. Overlap

- `bridge_text_t` is a list of bytes with no room in the row. Option C makes it a list field, so one rule serves both.
- The index of references already lists the fields of a type that Bridge must visit at a barrier: `docs/decisions/entity_references.md`. A list field joins that list.
- The relay of a reload already lays out the values of a struct again. An element of a list is laid out the same way.
- `module_count_pointing` keeps a share for rows that hold its strings. Option C removes that rule, since no string lies in a share.

Thus option C adds a field kind, a heap, an entry to resize, and a pass that frees.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Partly: a long string costs a new `alloc` | Partly | Yes: a room in the row, and the heap only for a list that outgrows it | Partly: one more table per list type |
| Scalable | No: the arena fills | Partly | Yes | Yes |
| Future-proof | No | Partly | Yes | Partly |
| Modular | Partly: a share stays for rows of other modules | Partly | Yes: no share holds a list | Yes |
| Composable | Partly | Partly | Yes | Partly |
| Extensible | No: a list has no type | Yes | Yes | Partly |
| Minimal | Yes | Partly: two rules of ownership | Yes: one rule | Partly |
| Explicit | No: the type of a list is unknown | Partly: which bytes are live is unknown | Yes: each field states its type and owns its bytes | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Partly: a leak changes what fits | Yes: the heap places by address | Yes |
| Control | Partly | Partly | Yes: `[budget] heap` | Yes |

## 7. Tailor

Option C is the base. Each row names a fork, its choice, and the need behind that choice.

| Fork | Decision | Need |
| --- | --- | --- |
| The field | `BRIDGE_LIST(T, N) name;` in C: a `bridge_items_t` head, then a room of `N` elements of type `T` in the row. `N` is 1 at least. The descriptor holds what the macro makes: `struct { bridge_items_t head; T items[N]; } name;`. | Explicit |
| The head | `at` and `count`, 4 bytes each, in the row. The row keeps `count` only: `at` serves an attach, and Bridge writes it 0 in a row. | Explicit |
| The cell | `at` and `room` of each list lie in a cell of Bridge, outside the row: *The place of the cell*. `at` is 0 while the elements lie in the row. | Explicit |
| A string | `bridge_text_t` keeps its name and its 8 bytes, and becomes the same head, with no room in the row: a list of bytes. | Minimal |
| The owner | The field owns its bytes, for a string too. No two fields name the same bytes. | Explicit, Minimal |
| The proof of an owner | A module never writes a cell, so no head names a block of another owner. Bridge also records each block with its entity and its type, and checks that record at a copy, a resize and a free. | Modular |
| The needs against option B | A `free` of the module would make two rules of ownership. A forgotten call leaks, and a save, a clone and a reload could not tell which bytes are live. | Explicit, Deterministic |
| A write in place | A system that writes the type changes elements and `count` in place, up to `room` of the cell. Each reader bounds `count` by that room. | Fast |
| More room | The entry `resize` queues a change. At the barrier, in the order of the queues, it moves the elements into a heap block of the new room. Until then the old room serves. | Deterministic |
| An attach | A head whose `at` is not 0 hands over `count` elements in the scratch arena: an offset into the private memory, as for each entry. `attach` copies them into the queue after the value, so they count in `changes`. The barrier places them. | Deterministic |
| The queued form | In the queue, the elements follow the value, and `at` gives their distance from its start. A host edit and the settings use the same form. | Minimal |
| Where the elements go | `count` up to `N` goes in the row, with `at` 0 in the cell. A longer list takes a block of `count` elements. | Fast |
| The frees | Only a barrier frees a block: at an overwrite, a `resize`, a detach and a destroy, after the observers of that barrier ran. No reader of a phase meets a freed block. The one exception is a load whose settings fail: it frees the blocks that those settings placed, before any system of the module ran. | Deterministic |
| A clone | A copy gets its own block, with the same elements. | Explicit |
| The heap | `[budget] heap` bytes of the shared memory, beside the persistent arena. `BRIDGE_NONE` refuses each type with a list field. The approval put the lists in the arena, inside its budget. The arena never frees, so a heap that frees takes a region and a budget of its own. | Control |
| The elements | An element is a value of any type that a field can be, but a list, a string or a reference. Those would need a visit of each element at a barrier. | Minimal |
| The placement | Only a barrier places a block, in the order of the queues, so threads change no offset. A load is the one exception: the settings of a module place their text before its systems run. No reader meets that block. The heap is a region, as the columns are: the smallest free range that fits, in steps of 16 bytes. Adjacent free ranges merge. | Deterministic, Minimal |
| No room | An attach or a clone writes the list empty, and a `resize` leaves it as it was. The module fails at that barrier, as for `[budget] tables`, and the record names `[budget] heap`. | Explicit |
| A reload | A reload keeps each list field that a type had, with its type of elements and its `N`. It can add list fields, and move them. Else it is refused: the blocks hold elements of the old layout. | Explicit |
| An unload | A row that goes frees its blocks. A row that stays keeps them. No share of a module holds a string, so no share stays for rows. | Modular |
| The settings | A setting of a `bridge_text_t` copies the text into a heap block of the field, at the load. | Explicit |
| The host | `bridge_alloc` keeps its role for module bytes. A host edit gives its elements in the queued form. `bridge_read_list` replaces `bridge_read_text`: it names an entity, a type and a field. It gives the elements, their count and their room, for an inspector or a save. | Minimal |
| The description | `BRIDGE_FIELD_LIST`, with the type of the elements and the room in the row. | Explicit |

### The place of the cell

A backend bounds each access of a module that it does not trust, and a module writes its rows in place.
So `at` and `room` in the row would let a module name any block, and a backend cannot see the record of the owners.
The cell of each list therefore lies in a block of the column region that only a barrier writes.

- A type with lists gets one block at `declare`: a `bridge_list_record_t`, a `bridge_list_field_t` for each list, then the cells.
- The cells hold one cell for each list and each entity index of the budget. A singleton has one.
- The header gives `heap_lo` and `heap_hi`, and `lists`: where the block of each declared type is, or 0.
- An accessor finds the cell from the entity of the coordinate, so the cells stay put when rows move.
- It bounds `count` by `room`, and checks that the block lies between `heap_lo` and `heap_hi`.
- Native builds read through the same accessors, so one rule covers both backends.

The cost of the cells grows with `[budget] entities`, not with the rows that hold the type.
For example, 100,000 entities and a type with 2 lists take 1.6 MB: 8 bytes times 2 times 100,000.
In exchange, a swap or a drop of a row writes no cell, and a reload carries a cell only when its list moves.
A cell in each row would move at each of these, and a backend would bound one more column.

When `[budget] columns` has no room for the cells, `declare` refuses the type, and the module does not load.
The world itself is made, since its budget does not know the types to come.
The reason names the type, its count of lists and the bytes of `columns`: `docs/extern/bridge_abi.h.md`, *A declaration*.

```text
type '<type>' holds <count> lists or strings, and [budget] columns of <bytes> bytes has no room for their cells
```

| Option | Why it was not taken |
| --- | --- |
| Heap bounds in the header alone | A module that writes its row could still name the block of another type. |
| Heap bounds and a map of owners, 8 bytes for each 16 bytes of heap | It costs half the heap, and a backend checks the map at each access. |
| Copies through an entry, with no read in place | It breaks the write in place of a system. |
| A cell in a column of each table | Each move of a row would carry its cells. The cells by entity cost 8 bytes for each list and entity of the budget, as a direct-indexed cell does. |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A head of 8 bytes for each list field in the row. A cell of 8 bytes for each list and entity of `[budget] entities`, from `columns`. At a barrier, a visit of the list fields of each changed value that goes, as for references. Each placement walks the free ranges once. The record of the heap takes 32 bytes of host memory for each 16 bytes of heap. |
| BB-Native | The 14th entry, `resize`, with `bridge_resize_t`. `BRIDGE_LIST`, `bridge_items_t`, the cell types, `BRIDGE_FIELD_LIST` and the three fields of the header come with the headers. Its SDK reads each list through the accessors. |
| BB-Wasm | The import `resize`, the same types in the SDK, and accessors that read a list through its cell, bounded by `heap_lo` and `heap_hi`. |
| Bridge-Host | `[budget] heap`, `bridge_read_list` with `bridge_list_ref_t`, and the queued form in host edits. |

### The versions

The seam is still open, so `BRIDGE_ABI` stays 1: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`bridge_text_t` keeps its 8 bytes, but `at` no longer names bytes in the arena. Each module that holds one builds again.
The header grows from 136 to 148 bytes, so the scratch arena begins at 152.
The size of each type stays, so a save needs no relay of its layout.

### Snapshots

The record of the free ranges lies outside the shared memory. So a snapshot of the world and its restore must carry it with the blocks.
The cells lie in the column region, so a snapshot of the shared memory holds them.
Item N2 takes that into its own record.

## 8. Conclusion

The record chooses option C, with *7. Tailor*: a list field that owns its bytes, in a heap that frees, for strings too.

- Option A is rejected: it keeps fault 1, and a list has no type. `alloc` stays for module bytes. It comes back if a host cannot spare memory for a heap.
- Option B is rejected: a forgotten `free` leaks, and no part can tell which bytes are live. It comes back if a list must outlive its field.
- Option D is rejected: a list in a struct has no place. It comes back if a query must match on the elements of a list.

Two choices differ from the approval, with their reasons:

- The approval put the lists that outgrow the row "in the arena, inside its budget". The arena is a bump region that never frees. So the heap is a region of its own, with `[budget] heap`, and a host sizes the two apart.
- Only a barrier places and frees a block, but for a load. Its settings place their text, and a failed seed frees it, before any system runs.

The behaviors of *3. References* that the tailor answers:

- Unity's default room of 128 bytes: none. `N` is stated in each field, since a default would hide the size of a row (Explicit). A default comes back if most fields of the games state the same room.
- Unity never moves a list back into the chunk. Bridge does, but only at a `resize` to a room of `N` or less. So a short list needs no heap block and no indirection (Fast, Minimal). No list moves back by itself.
- Bevy's `ComponentCloneBehavior`: a clone copies each list into a block of its own. A type that a clone must leave out states `BRIDGE_ON_CLONE_SKIP`: `docs/decisions/clone.md`.

The containers of the other references, with the verdict, the reason and the need of each:

- Unity `FixedString`: In. It is an array of `char` in the row, with a fixed room: `BRIDGE_FIELD_CHAR` with its count. The case `module_config.settings-of-every-kind` of `tests/shared/cases/config.toml` seeds and reads such a field. Need: Fast.
- Unity native containers in a component: Out. A component holds a pointer to memory of its own, and no other part can follow it. A list field owns its bytes in the heap, and a save, a clone and a reload follow it. Need: Explicit. It comes back if a module must give a host memory that no heap can hold.
- flecs `EcsMap`, Bevy `HashMap` and `HashSet`, and the associative containers of EnTT: Out. A list field of pairs, kept in key order by the module, gives a lookup with an order that does not depend on addresses. Needs: Deterministic, Minimal. It comes back if many games must search a field by a key, and a list costs too much time.
- flecs `EcsOpaque`: Out. Each field of Bridge is a stated kind in the description, which the host, the save and the net read. An opaque type hides its layout from them. Needs: Explicit, Modular. It comes back if a type must hold a layout that no kind of field describes.
- Unity `BlobAssetReference`: Out. Shared data that does not change is a singleton, or an entity with list fields that others name by its id. Need: Minimal. It comes back if many entities must each name a different large block that does not change, and an entity cannot hold it.
- The compact encodings of Mass: Out. A field has a stated width of integer, and the module states the scale. Needs: Minimal, Explicit. It comes back if a save or the network must pack values that a module cannot pack.
