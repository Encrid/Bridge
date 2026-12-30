/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_H
    #define BRIDGE_SRC_STORAGE_H

    #include "bridge.h"
    #include "bridge_abi.h"

constexpr uint32_t STORAGE_HASH_MOST = 1u << 31;
constexpr enum bridge_oper STORAGE_PROBED = (enum bridge_oper)8;

typedef struct bridge_world bridge_world_t;
typedef struct module module_t;
typedef struct bridge_system bridge_system_t;
typedef struct storage storage_t;
typedef struct storage_type storage_type_t;
typedef struct storage_moving storage_moving_t;
typedef struct storage_terms storage_terms_t;
typedef struct declared_type declared_type_t;

typedef struct {
    uint32_t *at;
    uint32_t count;
    uint32_t keeps;
} storage_refs_t;

typedef struct {
    uint32_t at;
    uint32_t item;
    uint32_t room;
} storage_list_t;

typedef struct {
    bridge_changed_t *out;
    int max;
    int count;
} storage_changes_t;

typedef struct {
    storage_list_t *at;
    uint32_t count;
} storage_lists_t;

typedef struct {
    storage_type_t *type;
    enum bridge_oper oper;
} storage_term_t;

typedef void (*storage_heard_t)(void *ctx, uint64_t id,
    enum bridge_event event, const uint32_t *olds);

typedef struct {
    enum bridge_event events;
    storage_heard_t heard;
    void *ctx;
} storage_listener_t;

typedef struct {
    uint32_t from;
    uint32_t to;
    uint32_t len;
} storage_run_t;

typedef struct {
    storage_type_t *from;
    storage_type_t *to;
    const storage_run_t *runs;
    uint32_t run_count;
} storage_move_t;

typedef struct {
    uint32_t entities;
    uint32_t entities_peak;
    uint32_t tables;
    uint32_t tables_peak;
    uint32_t references;
    uint32_t references_peak;
} storage_usage_t;

typedef void (*storage_visit_fn_t)(storage_t *r, uint32_t index, void *ctx);
typedef void (*storage_changed_fn_t)(void *ctx, const storage_type_t *type);

[[nodiscard]] storage_t *storage_create(bridge_world_t *w);

void storage_destroy(storage_t *r);

typedef struct {
    uint32_t size;
    uint32_t align;
    enum bridge_storage kept;
    uint32_t lists;
    const char *name;
    declared_type_t *declared;
} storage_shape_t;

[[nodiscard]] storage_type_t *storage_declare(storage_t *r,
    const storage_shape_t *shape);

uint32_t storage_count_free_sets(const storage_t *r);

uint32_t storage_count_free_direct(const storage_t *r);

void storage_undeclare(storage_t *r, storage_type_t *type);

[[nodiscard]] storage_terms_t *storage_lay_terms(storage_t *r, uint32_t k,
    const storage_term_t *terms, uint32_t count);

[[nodiscard]] storage_terms_t *storage_take_terms(storage_t *r,
    const storage_term_t *terms, uint32_t count);

[[nodiscard]] storage_terms_t *storage_add_system(storage_t *r,
    const storage_term_t *terms, uint32_t count);

[[nodiscard]] storage_terms_t *storage_add_observer(storage_t *r,
    const storage_term_t *terms, uint32_t count,
    const storage_listener_t *listener);

void storage_forget(storage_t *r, storage_terms_t *terms);
void storage_hear_messages(storage_t *r, storage_terms_t *o);
void storage_unhear_messages(storage_t *r, const storage_terms_t *o);
int storage_read_messages(const storage_t *r, const storage_type_t *type,
    uint8_t *out, uint32_t len);

void storage_apply(storage_t *r, bool left);

void storage_validate_scan(storage_t *r, storage_changed_fn_t fn, void *ctx);

void storage_validate_cells(storage_t *r, storage_changed_fn_t fn,
    void *ctx);

void storage_validate_baseline(storage_t *r);

[[nodiscard]] bool storage_make_writable(storage_t *r, module_t *m);

void storage_let_use(const storage_t *r, module_t *m,
    const storage_type_t *type, bool write);

void storage_end_use(const storage_t *r, module_t *m,
    const storage_type_t *type);

void storage_let_keep(storage_t *r, const storage_type_t *type, bool keep,
    bool copied);

uint32_t storage_reserve(storage_t *r, uint32_t range, uint64_t *ids,
    uint32_t want);

[[nodiscard]] bool storage_make_ranges(storage_t *r);

void storage_place(storage_t *r, uint64_t id);

void storage_free_ranged(storage_t *r, uint32_t index);

void storage_drop_ranges(storage_t *r);

[[nodiscard]] bool storage_make_refs(storage_t *r);

void storage_fold_clone(storage_t *r, const uint8_t *pairs, uint32_t count);

void storage_place_clones(storage_t *r);

void storage_drop_refs(storage_t *r);

void storage_set_refs(storage_t *r, storage_type_t *type,
    const storage_refs_t *refs);

void storage_room_refs(storage_t *r, bool moves);

void storage_settle_refs(storage_t *r, bool left);

void storage_doom(storage_t *r);

void storage_seek_left(storage_t *r);

[[nodiscard]] uint32_t storage_holds_refs(const storage_type_t *type);

[[nodiscard]] bool storage_take_list_cells(storage_t *r,
    storage_type_t *type, uint32_t count);

void storage_put_record(storage_t *r, const storage_type_t *type);

void storage_set_lists(storage_t *r, storage_type_t *type,
    const storage_lists_t *lists);

typedef struct {
    const void *items;
    uint32_t room;
} storage_list_view_t;

[[nodiscard]] int64_t storage_read_list(const storage_t *r,
    const storage_type_t *type, const bridge_list_ref_t *ref,
    storage_list_view_t *view);

const storage_list_t *storage_find_list(const storage_type_t *type,
    uint32_t at);

void storage_forget_fields(storage_t *r, storage_type_t *type);

bool storage_has_type(const storage_t *r, uint64_t id,
    const storage_type_t *type);

void storage_add_ref(storage_t *r, uint32_t holder, uint32_t type,
    uint64_t target);

void storage_forget_ref(storage_t *r, uint32_t e);

typedef struct {
    uint64_t target;
    const storage_type_t *type;
    uint64_t *out;
    uint32_t room;
} storage_holders_t;

[[nodiscard]] uint32_t storage_list_holders(const storage_t *r,
    const storage_holders_t *h);

void storage_mend_refs(storage_t *r);

void storage_free_empty(storage_t *r);

uint32_t storage_take_ranged(storage_t *r, uint32_t place);

[[nodiscard]] int storage_claim(storage_t *r, uint64_t id);

void storage_unclaim(storage_t *r, uint64_t id);

uint64_t storage_id_of(const storage_t *r, uint32_t index);

[[nodiscard]] int storage_hold_runs(storage_t *r, size_t modules);

[[nodiscard]] int storage_publish(storage_t *r, module_t *m,
    const char **list);

void storage_end_publish(storage_t *r);

void storage_count_table(storage_t *r, uint32_t t);

void storage_note_filled(storage_t *r, uint32_t t);

bool storage_holds_rows(const storage_terms_t *s);

bool storage_renews(const storage_terms_t *s);

void storage_keep_lead(storage_terms_t *s, bool holds);

void storage_count_written(storage_t *r, const bridge_system_t *s);

void storage_mark_written(storage_t *r, const bridge_system_t *s);

void storage_tick(storage_t *r);
void storage_filter_spans(const storage_t *r, const bridge_system_t *s);
bool storage_set_toggle(storage_t *r, uint64_t id, const storage_type_t *type,
    bool on);

int storage_list_tables(const storage_t *r, bridge_table_row_t *out, int max);

int storage_list_changes(const storage_t *r, uint32_t since,
    bridge_changed_t *out, int max);

uint64_t storage_take_image(const storage_t *r, uint8_t *at, uint64_t room);

int storage_apply_image(storage_t *r, const void *at, uint64_t len,
    char *why);

int storage_seed_image(storage_t *r, const void *at, uint64_t len,
    char *why);

uint64_t storage_sum_image(const storage_t *r);

uint64_t storage_take_delta(const storage_t *r, uint32_t since, uint8_t *at,
    uint64_t room);

int storage_apply_any(storage_t *r, const void *at, uint64_t len,
    char *why);

bool storage_mark_rows(storage_t *r);

void storage_drop_row_marks(storage_t *r);

void storage_follow(storage_t *r);

int storage_table_types(const storage_t *r, uint32_t t, uint32_t *out,
    int max);

int storage_read_column(const storage_t *r, uint32_t t,
    const storage_type_t *type, bridge_column_t *out);

int storage_read_cells(const storage_t *r, const storage_type_t *type,
    bridge_cell_t *out, int max);

int storage_read_value(const storage_t *r, uint64_t id,
    const storage_type_t *type, bridge_buffer_t out);

typedef struct {
    const bridge_match_t *query;
    uint64_t *out;
    int max;
    int count;
} storage_match_t;

int storage_match(const storage_t *r, storage_match_t *m);

uint32_t storage_count_tables(storage_t *r);

storage_usage_t storage_usage(const storage_t *r);

bool storage_is_reshaped(const storage_t *r);

uint32_t storage_count_carriers(storage_t *r, const storage_type_t *type);

uint32_t storage_count_off(storage_t *r, const storage_type_t *type);

void storage_visit_carriers(storage_t *r, const storage_type_t *type,
    storage_visit_fn_t visit, void *ctx);

enum storage_moved : uint8_t {
    STORAGE_MOVED = 1,
    STORAGE_NO_ROOM = 2,
    STORAGE_NO_MEMORY = 3
};

[[nodiscard]] storage_moving_t *storage_open_moves(storage_t *r,
    const storage_move_t *moves, uint32_t count);
[[nodiscard]] enum storage_moved storage_try_moves(storage_moving_t *v);
[[nodiscard]] enum storage_moved storage_convert(storage_moving_t *v);
void storage_close_moves(storage_moving_t *v);

void storage_drop(storage_t *r, storage_type_t *type,
    enum bridge_on_unload policy);

void storage_release(storage_t *r, const uint64_t *ids, uint32_t count);
uint32_t storage_count_free(const storage_t *r, uint32_t range,
    uint32_t most);
bool storage_skips_free(const storage_t *r);
void storage_mark_ids(const storage_t *r, module_t *m);
void storage_give_ids(storage_t *r, module_t *m);
void storage_note_ids(module_t *m, uint32_t tick, uint32_t added);
uint32_t storage_ids_tail(const module_t *m, uint32_t since);

void storage_hand_out(storage_t *r, const uint64_t *ids, uint32_t count);

typedef struct {
    uint8_t *row;
    bridge_list_cell_t *cells;
    bool set;
} single_kept_t;

enum storage_given : uint32_t {
    STORAGE_GIVEN = 0,
    STORAGE_NO_HEAP = 1,
    STORAGE_NO_REFS = 2
};

[[nodiscard]] enum storage_given storage_give_single(storage_t *r,
    storage_type_t *type, const void *bytes, single_kept_t *kept);

#endif
