# src/bridge/bridge_cuts.def

This file names each cut of the rules, as `X(name)` in the list of its area. Only `src/bridge/bridge_cut.c` reads it, so a new cut compiles no other source again.
Each area has its own list, so the rules of 2 areas add their cuts in 2 places.
`docs/intern/bridge/bridge_cut.c.md` tells how a test build selects a cut.

## The cuts of the relay and of the storage

| Cut | What the test build does with it |
| --- | --- |
| `abi_relay_items` | A list relays as one run of bytes, with no check of its items. |
| `abi_relay_nested` | A refusal in a struct inside a struct does not stop the relay. |
| `abi_relay_undescribed` | A relay carries a field with no old description of its type. |
| `relay_name_walk` | A lookup of an old description by its name walks each of them. |
| `relay_levels` | The read of old descriptions goes on past the deepest level. |
| `relay_height` | Descriptions that hold one another too deep are taken, if the read met the inner ones first. |
| `relay_old_renames` | The renames of an old description are read. |
| `schema_name_twice` | A type can have 2 fields or 2 constants of one name. |
| `clock_flush` | `bridge_flush_clock` takes no count of `clock_back`, so the end of a world does not tell it. |
| `clock_at` | The record of a clock that went back reads the clock once more. |
| `storage_clone_stray` | The barrier reads the state of the source of a clone, also when its index is past the entity index. |
| `storage_delete_lists` | A delete at an unload does not free the lists of the other types of each carrier. |
| `storage_delta_modules` | `apply_delta` does not check the modules before the join of the sections. |
| `storage_merge_sets` | The join has room for the ids of 1 table only, and refuses a true delta. |
| `storage_aim_led` | A target query that a set leads does not test its terms of tables. |
| `storage_toggle_again` | A toggle that a barrier takes and gives again keeps its bit. |
| `restore_range_end` | An image whose index ends inside an id range is taken. |
| `restore_ranges` | An apply leaves the count of the ranges of the arena as it was. |
| `storage_merge_most` | The join gets memory for tables that no budget has room for. |
| `stop_no_fault` | A count that an image put at the limit stops the module with no fault, and the record has no reason. |
| `storage_delta_target` | A join that differs from the state that its delta states is taken. |
| `storage_drop_lists` | An unload that takes a type from its carriers does not free the lists of that type. |
| `storage_image_zero` | A place of an image that takes more than 8 zero bytes gets a byte of 1 in each 8 of them but the last. |
| `storage_keep_block` | A table that enters the list of kept tables gives no bytes back to `[budget] columns`. |
| `storage_marks_shape` | The refresh of the marks keeps the mark of a table whose types took another size or another storage. |
| `storage_resize_dropped` | `apply_resize` calls `count_dropped` with the id 0. So a resize of an entity that is not placed counts nowhere. |
| `storage_resize_freed` | `storage_resize_gone` does not call `is_alive`. So it passes an id of the generation after a freed index. |
| `storage_ref_counts` | The check of an image compares no count of references with the fields of the entities. |
| `storage_resize_generation` | `apply_resize` checks only that the index is in the range. So it counts a resize of a freed index as applied. `find_resized` still refuses it, so only the record changes. |
| `storage_room_row` | An entity that finds no room in a sparse set keeps the row of its table that it took first. |
| `storage_room_sets` | An entity that finds no room in a sparse set keeps the rows of the sets before it. |
| `storage_run_order` | The barrier takes next the module whose next run has the highest turn, and not the lowest. |
| `storage_seed_back` | Settings that find no room in the heap leave a singleton that was set as not set. |
| `storage_seed_ends` | New settings leave the heap blocks of the kept value in the heap. |
| `storage_seed_refs` | Settings leave the index of references as it was, and count no reference of the singleton. |
| `storage_seed_room` | Settings give a singleton its value with no room in `[budget] references`. |
| `storage_touch_kept` | The barrier does not mark an empty table that it takes back from the kept tables. |
| `storage_unkeep_early` | An empty table that gets no block for a row does not go back to the kept tables. |
| `abi_clone_in_turn` | `clone` reads each source after it wrote the new id of the source before it. So a source that shares its bytes with `out` can be a new id. |
| `storage_memory_told` | An image that gets no memory for its room is refused with the text `a queue is longer than its room`. |
| `abi_unmade_stays` | Storage keeps a type whose zero value got no memory, and the declaration is refused: `docs/intern/abi/abi_make.c.md`. |
| `storage_match_told` | An image with a wrong flag of the matches of a system is refused with the text about `[budget] tables`. |
| `range_ties` | The sort of the ranges puts 2 ranges with 1 first index in the order against their places in the list. |
| `range_budget_late` | `bridge_create` holds the ranges against a `[budget]` that its check refused. |
| `losses_fit` | A load takes a `loss_count` above `UINT32_MAX`, and keeps only its 32 low bits. |
| `worker_ids` | A load takes a module whose worker gets fewer ids than its `spawns`. |
| `usage_gaps` | `bridge_usage` counts the gaps that unloaded modules left in the persistent arena. |
| `usage_ids` | `bridge_module_usage` counts the ids that a spawn took, and not the ids of the workers. |
| `changes_apart` | The rows of a sparse set stamp its table, and not its type. |
| `stamps_age` | No barrier and no level moves the old stamps, so a stamp can be older than 2^32 ticks. |
| `stamps_unwalked` | A system that filters and writes marks also the tables that its filter left out. |
| `systems_age` | The last run of a system that is off is not moved, so it can be older than 2^32 ticks. |
| `marks_age` | The ticks of the marks do not move, so a mark older than 2^31 ticks reads as a change. |
| `marks_drop` | The marks go at each multiple of 2^29 ticks, so the next delta holds each row. |
| `ids_age` | The ticks of the ids that a module got do not move. |
| `find_room` | A phase can ask for a type whose cells do not fit in the spans. |
| `found_room` | An apply takes the found types of an image, also if the cells do not fit. |
| `empty_view` | An instance that no barrier saw shuts down with the header of its creation. |
| `spans_bare` | A module starts with spans that do not hold the ranges that it owns. |
| `holders_unseen` | In the `shutdown` of an instance that no barrier saw, `holders` answers from the true world. |
| `publish_packed` | A module stops when its lists do not fit after a place that its spans left. |
| `tables_over` | An image with more tables than `[budget] tables` is taken. |
| `table_links` | An image is taken in which a table that is not kept has a link of the kept ones. |
| `stopped_work` | A stopped module that had triggers has work at each barrier, and a peer that took its image does not know it. |
| `held_work` | A module that has ids to give back, and no other work, leaves the work list. |
| `stamp_of_set` | A new type keeps the stamp that its id had, so the images of 2 equal worlds differ. |
| `spawn_work` | A spawn of the host counts as work of its module only when it refills the reserve. |
| `value_message` | An entity has a value of a message type, if it carries the first direct-indexed type. |
| `convert_off` | A toggle that gets another layout turns each row on. |
| `abi_move_message` | A reload moves a carried type to a message, and its values go with no word. |
| `told_apart` | Two triggers of one entity in a row stay 2 triggers. |
| `stop_unsaid` | A world stops with no record. |
| `stop_unrefused` | A stopped world takes each call. |
| `written_apart` | A write term marks and counts only the tables of the spans, also when it writes another table. |
| `image_sets_mark` | An apply reads the stamps of the sparse sets with no check of their mark. |
| `image_shape` | An apply takes an image whose shape is not the one of the world. |
| `doom_husk` | A cascade dooms a husk too, and destroys it. |
| `clear_early` | A field of clear of a holder that a cascade dooms becomes 0 before the observers get its value. |
| `mend_early` | The same, when an unload or a release destroys the target. |
| `clear_unmarked` | Marks no column when an attach gives a reference that a barrier clears. |
| `changes_taken` | Lists no rows of a table whose id a sparse set took. |
| `written_gone` | Marks no table when a system leaves its walk empty by its own changes, after a write through a target term. |
| `written_idle` | A write through a target term marks its column in each table also when the terms of the system match no table. |
| `marks_stamped` | A take holds each row of a column with a stamp as changed, also when its cell has the same bytes. |
| `forget_held` | A barrier keeps the entries of each entity that it changed, also of one that it destroyed. |
| `refail_unpublished` | A reload that fails after the `shutdown` of the old instance leaves the blocks of ids and the spans as they were. |
| `lent_early` | The `shutdown` of an old instance hands out the ids that the new one took too. |
| `clone_refilled` | An image is refused when a clone waits with a new id that left the block of its module. |
| `clone_forged` | An apply takes each id for the new id of a clone that waits. |
| `cells_message` | `bridge_read_cells` reads the cells of a message. |
| `queue_gaps` | An attach with lists leaves the bytes between its value and its items as the queue had them. |
| `list_gaps` | A list that takes a block leaves the bytes after its last item as the heap had them. |
| `resize_gaps` | A resize leaves the room after the items that it keeps as the heap had it. |
| `move_refs_first` | A move counts the references in the order of its entities, so one can lack those that a later one gives back. |
| `read_past` | A delta reads the stamp of 1 reference past the last one. |
| `handed_freed` | The cells of a table that was given back still say that it carries its types. |
| `reload_group_rival` | A change of a type in a group passes over the new instances that hold the type as it was. |
| `reload_group_order` | The new instances of a group start as the host lists them. |
| `reload_group_finder` | A module of a group that found a type can start before the one that declared it. |
| `reload_group_field` | A field of a type states no order in a group: the module that declared the type of the field can start last. |
| `reload_holds_old` | After a move to another storage layout, a type of another module still has a field of the old type. |
| `moved_names_moved` | A type counts as changed when a field type only moved to another storage layout. |
| `reload_config` | A reload forgets the settings component of the module. |
| `declare_twice` | A new instance can state a type 2 ways. |
| `publish_worker` | A barrier counts a worker as published, so its slice can keep old spans. |
| `backend_stays` | The end of a world leaves its backends as they are. |
| `find_takes` | A find of a new type takes memory, also in a phase. |
| `holder_near` | A reload looks for a holder of a type only among the types that have it as a field. |
| `reload_group_near` | A member of a group waits only for the types of its own fields. |
| `group_moves_twice` | A type that 2 members declare counts as 2 moves. |
| `reload_orphan` | A reload cannot change a type that no module declares. |
| `gaps_of_types` | The list of what is free in the columns has room for 1 block of each type, and not for 2. |
| `off_hears` | An observer that is off gets each event in its list. |
| `replaced_stays` | A type that no module declared stays after a reload replaced it. |
| `replaced_rows` | Such a type goes, and its empty tables and the rows of a type below it stay. |
| `stake_worker` | A slice other than the first cannot destroy what its module may write. |
| `reload_left` | A reload takes a type that would keep the old layout of a field. |
| `space_lost` | An image can state bytes that no gap and no owner holds. |
| `tables_left` | An apply leaves the first table past the ones of the image as it was. |
| `claim_turned` | A claim of the source ends the program if it holds. |
| `slices_jobs` | The pool has room for the jobs of the systems only, and not for those of the slices. |
| `trace_name_moves` | The end of a run gives the name of its system at another address than the begin. |
| `image_asked` | An image leaves out the types that wait for a barrier. |
| `usage_most_ids` | The most entities are those of the last image. |
| `usage_most_tables` | The most tables are those of the last image. |
| `image_say_first` | The reason of a refused image names the type where the walk stopped, also when the world has it as it is. |
| `slice_find` | A system that splits can call `find`, so the slices ask in no fixed order. |
| `unmade_direct` | The refusal of a direct-indexed type that has no room speaks of lists. |
| `enum_counts_up` | A constant with no value is taken when the count is past its integer. |
| `systems_slices` | The row of a system that splits says 1 slice more than it has. |
| `apart_name` | The record of the rows that stay apart names the first type of the world. |
| `drop_cells` | An unload strips each entity of a direct-indexed type, also with the policy sweep. |
| `filled_again` | A table counts as filled again at each note, also when nothing changed. |
| `declare_zero` | The cells of a new type keep the bytes that the block had before. |
| `found_twice` | An image can say that a module found the same type 2 times. |
| `grow_exact` | A table that grows asks for the rows that it needs and no more, with each table_growth. |
| `message_fits` | A message that ends at the last byte of the batch is refused. |
| `given_before` | A singleton that takes its settings hides each type from its observers but its own. |
| `list_count_most` | The count of a list is that of its head, also when it is past the room. |
| `stake_bare` | A destroy leaves an entity that carries nothing. |
| `owned_room` | The rows of access start in the last range of the list of the owned ranges. |
| `page_returned` | A delta counts the page after the last id too, if ids were there that a failed init gave back. |
| `reserve_left` | An entity that finds no table still asks for its rows in the sparse sets. |
| `holder_single` | The holder of an entity that a singleton holds has the id 1, and not 0. |
| `type_texts` | The blocks of a type that goes stay in the heap. |
| `switch_stopped` | A world that has stopped refuses to turn a system on or off. |
| `others_none` | The refusal of another storage layout names no other module that declares the type. |
| `heap_full` | An image whose heap holds as many blocks as it has room for is refused. |
| `phase_from_twice` | A config can map 1 name of a phase 2 times, and the first map holds. |
| `validate_any` | A system with a write term can change each column with no warning. |
| `convert_cells` | A reload leaves the cells of the lists of a value empty. |
| `relay_list_moved` | A reload refuses a list when its item type has a new record, also one with the same component layout. |
| `relay_list_relaid` | A reload keeps a list when its item type is laid out again. |
| `relay_list_inner` | A reload takes the loss of a struct that holds a list. |
| `found_queued` | A module can queue a change of a type that it found, and then declare the type another way. |
| `convert_rooms` | A list that a reload adds to a row has the room 0. |
| `convert_lone` | An entity whose type becomes a singleton gives it the cells of index 0. |
| `convert_unmarked` | A reload writes the values of a moved type, and does not mark them as changed. |
| `rekey_owner` | The blocks of a type that becomes a singleton stay those of the entity. |
| `relay_lost_twice` | The refusal of a loss names a field for each item of an array. |
| `gap_sum` | The next line of a fault that a gap held back gives the count of the records and not of the changes. |
| `phase_takes` | A phase asks for a block and frees it. |
| `barrier_takes` | A barrier asks for a block and frees it. |
| `batch_unticked` | The tick does not grow after the runs of a level, nor at a barrier. |
| `barrier_unticked` | A barrier that triggers no observer leaves the tick as it is. |
| `clone_chained` | A clone whose source is a clone of the same barrier copies the values that its source has by then. |
| `slices_settled` | The changes of a slice do not count as changes of its module when a barrier settles the failures. |
| `settle_unsorted` | A barrier writes its records in the order in which the modules came to the work list. |
| `target_dead` | A restore takes an image in which a reference names an entity that is dead. |
| `apply_uncounted` | An apply of an image or a delta leaves the count of each toggle in its column as it was. |
| `share_moved` | The mark of the shares does not see that an early range of a share has another place. |
| `triggered_word` | A barrier runs the observers of the first 64 jobs alone. |
| `matrix_word` | The order between 2 systems goes through a third one in its first word alone. |
| `shared_held` | The end of a world keeps the reservation of the shared block. |
| `pool_held` | The end of a world keeps its pool, with the event and the thread of each worker. |
| `restore_turned` | An apply takes the systems of a module in any order. |
| `index_past` | The index past `high` keeps what the world held before an apply. |
| `change_worker` | A change in the queue of a slice names a type by the old slots of that slice. |
| `change_narrow` | The room for a change counts only the low 32 bits of its size, so a change of 4 GiB is taken. |
| `removed_room` | The room for the removed values of an observer counts only the trigger of each, and not the bytes of its values. |
| `cells_typed` | A take does not see that a type took another size or other lists, so its delta holds the changed cells only. |
| `workers_stay` | The slices of a module that goes still count for the room of the jobs. |
| `kept_twice` | An empty table that is a kept one enters the list of the kept tables again. |
| `unborn_dead` | After an apply, the index shows an entry that no entity had as one whose entity is dead. |
| `ids_idle` | A module that got no new id is told as one that got other ids, so the next delta holds all of them. |
| `idle_works` | Each module and each slice of the work list stays there, also with nothing to do. |
| `none_short` | A module that states no spawns is no longer marked as short of ids after its next refill. |
| `given_names` | An id that a module gives back stays in the fields that name it. |
| `worker_taken` | The check of an image skips the slices, so an image can name 1 id 2 times in the ids of a slice. |
| `bits_past` | The join reads the toggle of the first new row from the base, past the rows of the base. |
| `share_brought` | A reload that states less than the share of an image asks for almost 2^64 bytes. |
| `worker_short` | The barrier of a reload does not visit the slices of the new instance, so a slice can lack ids. |
| `share_empty` | An apply takes a range of 0 bytes in the share of a module. |
| `spare_unborn` | An apply takes a free entity with each generation, also with one that no id can have. |
| `low_passes` | An apply takes an id range whose first place to look is after a free id. |
| `work_told` | The first barrier after an apply visits only the modules that the image tells of. |
| `declare_rival` | A refused reload does not find the holder of a type if only the module that reloads declares that holder. |
| `ring_exact` | The log ring of a module has as many lines as its bytes hold, also if that is no power of 2. |
| `follows_narrow` | The place of the term that a target term follows is kept in 16 bits. |
| `runs_narrow` | The modules and the workers are added in 32 bits, so the order of the queues can have no room. |
| `slice_alone` | After an image, a slice with changes does not note its module. |
| `slice_takes` | After an image, each module with slices counts as one with work. |
| `reload_untried` | A reload does not try the move of the rows before it shuts the old instance down. |
| `reload_unchecked` | A reload does not check the types again after the shutdown of the old instance. |
| `reload_shows_new` | A shutdown finds the types of the new instance under the names of its own. |
| `reload_moves_first` | A reload moves the rows before it shuts the old instance down, so the changes of the shutdown name types that are gone. |
| `reload_waits` | A reload leaves the changes that wait to its shutdown. |
| `reload_chains` | A reload goes on while changes of observers still wait. |
| `shutdown_unshown` | A shutdown sees the places of the rows as they were at the last barrier that showed them to its module. |
| `shutdown_columns` | A shutdown sees the columns of the last barrier, and its queries see the tables of now. |
| `shutdown_query` | The queries of a shutdown give no row, and all else that it reads is right. |
| `spans_left` | A query slot with no room for its spans keeps what it held before. |
| `now_unread` | A publish passes over a stopped module while its exclusive system runs. |
| `filter_matched` | The filter of a query walks what the query matches, and not what its slot shows. |
| `lists_short` | A publish writes no list after a query with no room for its spans. |
| `end_left` | A publish with no room leaves the end of the spans of the one before it. |
| `bare_match` | An image can give a table or a row to a system with no terms. |
| `stake_apart` | A destroy takes an entity that carries nothing the module may write, if it has a type in a sparse set. |
| `left_fold` | The changes that found no room in a slice after the first one are in no count. |
| `posts_kept` | A message keeps the id of its type after that type goes. |
| `holders_bare` | `holders` answers in a world with no `[budget] references`. |
| `single_cascade` | A singleton can hold a reference that cascades. |
| `queued_exact` | `queued` writes nothing in a room of exactly its bytes. |
| `describe_exact` | `describe` writes nothing in a room of exactly its bytes. |
| `items_nested` | The items of a list can hold a reference. |
| `changes_exact` | A change that takes the last bytes of the changes is refused. |
| `pinned_shared` | A worker can run the job of a pinned system. |
| `validate_beside` | With `validate`, the systems of a level run beside each other. |
| `seed_taken` | A type gets the seeded place of a sparse set that another type has. |
| `lone_dropped` | A type that only the field of another type holds loses its values when the last module that found it goes. |
| `ids_unreturned` | A reload that fails after the old `shutdown` leaves the ids that this `shutdown` took free in the block of the module. |
| `held_alive` | `bridge_read_value` gives 0 for an id that lies in the block of a module and that nobody got. |
| `ended_ids` | A reload that fails after the old `shutdown` gives the ids of its new workers back as nobody had them. |
| `ended_member` | As `ended_ids`, but only for a member of a group that is not the first module that the world loaded. |
| `names_over` | A reference keeps the name of an id that goes since the new `spawns` are fewer. |
| `worker_given` | An image can tell that a worker took ids from its block. |
| `slices_turned` | The changes of the slices of a system come in the opposite order. |
| `namespace_start` | A module owns the names of each namespace that begins as its own one. |
| `term_plain` | The list of the terms gives each access as a read. |
| `described_plain` | The description of a type gives each kind as a struct. |
| `name_ends` | A name ends at its first zero byte when Bridge looks for its type. |
| `given_held` | `bridge_read_value` gives `BRIDGE_READ_DEAD` for an id that the host or an observer got since the last barrier. |
| `shutdown_dooms` | The apply of a shutdown tries the holders again that had no room. |
| `plan_moves` | A table that grows in a plan moves its values. |
| `listed_replaced` | The list of the types keeps a type that a reload replaces. |
| `rows_of_new` | In a reload, `holders` and `clone` look for the rows at the new type. |
| `reload_hears` | The new instance hears what the shutdown of the old one changes. |
| `reload_keeps` | The bytes of a refused instance stay used. |
