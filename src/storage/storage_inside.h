/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_INSIDE_H
    #define BRIDGE_SRC_STORAGE_INSIDE_H

    #include "inside.h"

constexpr uint32_t DEAD = 0xffffffffu;

constexpr uint32_t HELD = 0xffffffffu;

constexpr uint64_t COLUMN = 16;

enum folded : uint8_t {
    TOUCHED = 1,
    DESTROYED = 2,
    DROPPED = 4,
    SHORT = 8,
    MOVES = 16,
    HUSKED = 32,
    SHORT_REFS = 64,
    CLONED = 128
};

struct storage_type {
    uint32_t id;
    uint32_t size;
    uint32_t align;
    enum bridge_storage kept;
    uint32_t slot;
    uint32_t cells;
    uint32_t cells_len;
    uint64_t cell_hash;
    declared_type_t *declared;
    bool set;
    uint32_t *ref_at;
    uint32_t ref_count;
    uint32_t keep_count;
    storage_list_t *lists;
    uint32_t list_count;
    uint32_t list_record;
    uint32_t list_len;
    storage_terms_t *hearers;
};

typedef struct {
    uint64_t target;
    uint32_t holder;
    uint32_t type;
    uint32_t t_next;
    uint32_t t_prev;
    uint32_t h_next;
    uint32_t pad;
} storage_ref_t;

struct storage_terms {
    uint32_t count;
    uint32_t *type;
    enum bridge_oper *oper;
    uint32_t *list;
    uint32_t *pos;
    uint32_t matched;
    uint32_t filled;
    bool changed;
    bool used;
    bool picks;
    bool follows;
    bool lead_rows;
    enum bridge_event events;
    storage_heard_t heard;
    void *ctx;
    storage_terms_t *next_hearer;
};

typedef struct {
    uint32_t rows;
    uint32_t room;
    uint32_t block;
    uint32_t block_len;
    uint32_t incoming;
    bool live;
    bool touched;
    bool reshaped;
    bool sized;
    bool named;
    bool kept;
    bool filled;
    uint32_t set;
    uint32_t emptied;
    uint32_t keep_prev;
    uint32_t keep_next;
} table_t;

typedef struct {
    const uint8_t *name;
    uint32_t len;
    uint32_t id;
    uint32_t slot;
    uint32_t pad;
} storage_seed_t;

struct storage {
    bridge_world_t *w;
    bridge_entity_t *index;
    uint32_t high;
    uint32_t high_most;
    uint32_t free_head;
    uint64_t *ranged;
    uint64_t *spare;
    storage_ref_t *refs;
    uint32_t ref_used;
    uint32_t ref_peak;
    uint32_t ref_free_after;
    uint32_t ref_free;
    uint32_t ref_high;
    uint32_t *by_target;
    uint32_t *by_holder;
    uint64_t *ref_types;
    uint64_t *doom_bits;
    uint32_t *doomed;
    uint32_t doomed_count;
    uint64_t *left_bits;
    bool left;
    bool unclear;
    table_t *tables;
    uint32_t table_room;
    uint32_t table_free;
    uint32_t table_high;
    uint32_t table_most;
    uint32_t *table_next;
    uint32_t *hash;
    uint32_t hash_room;
    uint64_t *sets;
    uint32_t *columns;
    uint64_t *col_hash;
    uint32_t *stamps;
    uint32_t *row_stamps;
    uint32_t *page_stamps;
    uint32_t *ref_stamps;
    uint32_t *head_stamps;
    uint32_t words;
    uint32_t type_room;
    uint32_t terms_room;
    uint64_t *who;
    uint32_t *dirty;
    uint32_t dirty_count;
    storage_type_t **types;
    storage_type_t *type_pool;
    storage_terms_t *terms_pool;
    uint32_t *lists;
    uint32_t *term_types;
    enum bridge_oper *term_opers;
    storage_terms_t **systems;
    storage_terms_t **observers;
    uint32_t system_count;
    uint32_t observer_count;
    uint64_t *work;
    uint32_t *changed;
    uint32_t changed_count;
    uint8_t *folded;
    uint32_t *dest;
    uint64_t *at;
    uint64_t *attached;
    uint64_t *scratch;
    uint32_t set_room;
    storage_type_t **set_type;
    uint32_t *set_table;
    uint32_t *where;
    uint64_t *in_table;
    uint64_t *before;
    uint64_t *masked;
    uint32_t *olds;
    uint32_t list_types;
    uint32_t table_count;
    uint32_t keep_head;
    uint32_t keep_tail;
    uint32_t tags;
    uint32_t apart;
    uint32_t direct_room;
    uint32_t bit_words;
    storage_type_t **direct_type;
    uint64_t *given;
    uint64_t *husk_types;
    uint64_t *husks;
    module_t **heap;
    uint32_t heap_count;
    storage_seed_t *seeds;
    uint8_t *seed_text;
    uint32_t seed_count;
    uint64_t follows_sum;
    bool following;
    uint64_t delta_sum;
    bool delta_summed;
    struct row_mark **row_marks;
    uint32_t marked;
    struct cell_mark **cell_marks;
    uint32_t *cell_stamps;
    uint32_t *item_stamps;
    struct heap_mark *heap_mark;
    uint8_t *heap_copy;
    struct share_mark *share_mark;
    uint64_t type_sum;
    uint32_t typed;
    bool plans;
};

typedef struct {
    uint32_t index;
    uint32_t from;
    uint32_t row;
    uint32_t to;
    uint32_t at;
} row_move_t;

typedef struct {
    uint64_t id;
    const uint64_t *before;
    const uint64_t *after;
    const uint64_t *attached;
} seen_t;

typedef struct {
    storage_t *r;
    const storage_move_t *moves;
    uint32_t count;
    uint8_t *was;
    uint32_t *had;
} convert_t;

static inline uint64_t id_of(const storage_t *r, uint32_t index)
{
    return ((uint64_t)r->index[index].generation << 32 | index);
}

static inline uint32_t carrier_of(const storage_type_t *type, uint32_t index)
{
    return (type->kept == BRIDGE_SINGLETON ? 0 : index);
}

void storage_seat_seed(const storage_t *r, const char *name,
    storage_type_t *type);

void storage_drop_seeds(storage_t *r);

uint32_t storage_most_ids(const storage_t *r);

uint32_t storage_most_tables(const storage_t *r);

#endif
