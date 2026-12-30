/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_INSIDE_H
    #define BRIDGE_SRC_INSIDE_H

    #include "bridge.h"
    #include "bridge_abi.h"
    #include "bridge_backend.h"
    #include "heap.h"
    #include "os.h"
    #include "pool.h"
    #include "region.h"
    #include "schema.h"
    #include "storage.h"

typedef struct module module_t;
typedef struct declared_type declared_type_t;
typedef struct system_use system_use_t;

constexpr uint32_t IDS_LOG = 16;

typedef struct {
    uint64_t count;
    uint32_t tick;
    uint32_t added;
    uint32_t ticks[IDS_LOG];
    uint32_t from[IDS_LOG];
} ids_log_t;

typedef struct {
    uint32_t high;
    uint32_t low;
} id_mark_t;

typedef struct {
    uint64_t at;
    uint64_t sum;
    uint32_t held;
    bool said;
} say_gap_t;

typedef struct {
    uint32_t rows;
    const declared_type_t *type;
} module_loss_t;

typedef struct {
    char *name;
    char *path;
    void *lib;
    backend_api_t api;
    backend_t *be;
    enum backend_capability capabilities;
    backend_copy_fn_t copy;
    backend_memory_t *shared;
    uint64_t reservation;
    uint64_t guard;
    uint64_t granule;
} open_backend_t;

struct declared_type {
    char *name;
    storage_type_t *type;
    schema_t s;
    enum bridge_kind kind;
    enum bridge_storage storage;
    enum bridge_on_destroy on_destroy;
    enum bridge_on_clone on_clone;
    uint32_t size;
    uint32_t align;
    uint64_t fingerprint;
    char *desc;
    uint32_t desc_len;
    uint32_t declarers;
    _Atomic uint32_t users;
    declared_type_t **deps;
    uint32_t dep_count;
    void *zero;
    const storage_list_t *lists;
    uint32_t list_count;
    declared_type_t *replaces;
    bool superseded;
    uint32_t level;
    storage_run_t *runs;
    uint32_t run_count;
    char *lost;
    system_use_t *uses;
};

typedef struct {
    uint64_t id;
    enum bridge_event events;
} pending_t;

typedef struct {
    declared_type_t *touches;
    bool writes;
    bool filters;
    enum bridge_oper stated;
    uint32_t follows;
    uint32_t size;
    uint16_t field;
} system_term_t;

struct system_use {
    struct bridge_system *s;
    declared_type_t *type;
    system_use_t *next;
};

typedef struct {
    backend_func_t *fn;
    uint64_t calls;
    uint64_t nanos;
    int failed;
    int ended;
    int again;
    char why[256];
} slice_t;

typedef struct bridge_system {
    module_t *m;
    char *name;
    char *full;
    uint32_t full_len;
    uint32_t named;
    uint32_t phase;
    storage_terms_t *matched;
    storage_term_t *asked;
    enum bridge_event events;
    uint32_t terms;
    slice_t one;
    slice_t *slices;
    bool split;
    uint32_t level;
    uint32_t job;
    bool fresh;
    bool dirty;
    uint32_t at;
    uint64_t grouped;
    int parked;
    bool led;
    bool off;
    int observer;
    bool skips_idle;
    bool exclusive;
    bool applied;
    bool pinned;
    bool filters;
    bool ran;
    bool called;
    uint32_t seen;
    pending_t *pending;
    uint32_t pending_count;
    uint32_t pending_room;
    uint8_t *removed;
    uint64_t removed_size;
    struct bridge_system *next_triggered;
    uint32_t place;
    uint32_t span_at;
    uint32_t span_room;
    uint32_t shown;
    uint64_t turn;
    int64_t failures;
    say_gap_t gap;
    declared_type_t **changes;
    uint32_t change_count;
    uint32_t slot;
    uint64_t *stated_before;
    system_use_t *use;
    uint32_t use_count;
    system_term_t term[];
} bridge_system_t;

typedef struct {
    uint64_t turn;
    uint32_t at;
} module_mark_t;

struct module {
    bridge_world_t *w;
    char *identity;
    char *ns;
    char *stem;
    open_backend_t *on;
    backend_module_t *image;
    backend_instance_t *instance;
    backend_memory_t *memory;
    uint8_t *priv;
    uint8_t split;
    uint8_t slice;
    module_t **workers;
    module_t *main;
    uint32_t published;
    size_t priv_reserve;
    uint32_t scratch;
    uint32_t scratch_len;
    uint32_t ring;
    uint32_t ring_len;
    uint32_t ring_tail;
    uint32_t spans;
    uint32_t spans_len;
    uint32_t access_at;
    bool had_triggers;
    uint32_t spans_end;
    uint32_t spans_peak;
    declared_type_t **declared;
    enum bridge_on_unload *policy;
    bool *may_write;
    uint32_t declared_count;
    uint32_t asked_count;
    uint32_t found_count;
    bridge_system_t **systems;
    uint32_t system_count;
    bridge_system_t **observers;
    uint32_t observer_count;
    int64_t work_limit;
    uint64_t *ids;
    uint32_t id_count;
    uint32_t id_next;
    uint32_t id_room;
    ids_log_t ids_log;
    id_mark_t id_mark;
    int ids_short;
    int64_t spawns;
    int64_t persistent;
    uint32_t arena_at;
    uint32_t arena_left;
    uint32_t arena_share;
    range_t *owned;
    uint32_t own_count;
    uint32_t own_next;
    uint32_t own_room;
    uint8_t *queue;
    uint32_t queue_len;
    uint32_t queue_room;
    char **read;
    char **write;
    uint32_t read_count;
    uint32_t write_count;
    char **phase_from;
    uint32_t *phase_to;
    uint32_t phase_names;
    int pinned;
    uint32_t pins;
    uint64_t thread;
    int hot_reload;
    enum bridge_on_error on_error;
    backend_func_t *shutdown;
    int64_t shutdown_timeout;
    int64_t max_failures;
    int64_t failures;
    int changed_now;
    const char *fault_now;
    const void *reached;
    uint32_t left[5];
    say_gap_t gaps[8];
    uint64_t *writable;
    uint32_t barred;
    uint32_t unhanded;
    uint32_t skipped;
    uint32_t list_from;
    declared_type_t *config;
    int in_init;
    bool ending;
    bool unseen;
    int stopped;
    bool deaf;
    const void *running;
    uint64_t turn;
    module_mark_t *marks;
    uint32_t mark_count;
    uint32_t mark_room;
    uint32_t mark_at;
    module_t *reloads;
    bool regrouping;
    module_t *anew;
    module_t *lender;
    uint32_t lent;
    uint32_t range;
    const char *const *losses;
    uint32_t loss_count;
    module_loss_t *loss_rows;
    int refused;
    char why[256];
    module_t *next;
    module_t *next_work;
    bool working;
    bool linked;
    uint32_t renewed;
    uint64_t place;
};

enum change_op : uint32_t {
    CHANGE_DESTROY = 1,
    CHANGE_ATTACH = 2,
    CHANGE_DETACH = 3,
    CHANGE_CLONE = 4,
    CHANGE_RESIZE = 5,
    CHANGE_SEND = 6,
    CHANGE_SKIPPED = 7
};

typedef struct {
    uint64_t id;
    declared_type_t *c;
    uint32_t size;
    enum change_op op;
} change_t;
static_assert(sizeof(change_t) == BRIDGE_CHANGE_HEAD);

constexpr uint64_t TURN_LIFECYCLE = 1ull << 32;
constexpr uint64_t TURN_SYSTEM = 2ull << 32;
constexpr uint32_t NAME_MOST = 127;

typedef struct {
    char *module;
    uint32_t first;
    uint32_t end;
    uint32_t low;
    uint32_t slot;
} id_range_t;

typedef struct {
    uint64_t *bits;
    uint32_t n;
    uint32_t words;
} schedule_matrix_t;

typedef struct {
    char **names;
    uint32_t n;
    uint32_t *pairs;
    uint32_t pair_count;
    schedule_matrix_t reach;
} schedule_pairs_t;

struct bridge_world {
    bridge_sink_fn_t sink;
    void *ud;
    _Atomic uint64_t caller;
    open_backend_t *backends;
    uint32_t backend_count;
    uint64_t reservation;
    uint64_t guard;
    uint64_t granule;
    char *stopped_by;
    char *stopped_stem;
    char stopped_why[256];
    char stopped_name[256];
    char **phases;
    uint32_t phase_count;
    uint32_t barriers;
    uint32_t ticks;
    bool end_asked;
    bool again_asked;
    uint32_t turns;
    uint32_t parked;
    uint32_t arena_ranges;
    void *run_jobs;
    void **run_handed;
    void **run_lists;
    uint8_t *run_callers;
    void *run_slices;
    uint32_t worker_count;
    uint32_t job_count;
    bridge_system_t *triggered;
    void **build_in;
    uint64_t *build_bits;
    uint64_t build_stamp;
    schedule_pairs_t order;
    pool_t *pool;
    uint8_t *shared;
    size_t shared_len;
    size_t shared_reserve;
    bridge_entity_t *index;
    uint32_t entities;
    id_range_t *ranges;
    uint32_t *range_place;
    uint32_t range_count;
    uint32_t references;
    uint32_t arena;
    uint32_t arena_len;
    uint32_t columns;
    uint32_t columns_len;
    uint32_t sparse_sets;
    uint32_t sparse;
    uint32_t direct_indexed;
    uint32_t direct;
    uint32_t directory;
    region_t arena_space;
    region_t column_space;
    heap_t heap;
    uint32_t heap_at;
    uint32_t heap_len;
    uint8_t *messages;
    uint32_t messages_len;
    uint32_t message_used;
    uint32_t message_peak;
    bool messages_fresh;
    int layout_moved;
    uint32_t tables;
    uint32_t max_types;
    uint32_t max_systems;
    uint32_t max_terms;
    storage_t *storage;
    declared_type_t **types;
    uint32_t type_count;
    declared_type_t **listed;
    uint32_t listed_count;
    bridge_system_t **systems;
    uint32_t system_count;
    module_t *modules;
    uint32_t module_count;
    module_t *work;
    const module_t *writer;
    bool work_mixed;
    bool work_told;
    uint64_t places;
    uint32_t max_modules;
    bool profile;
    bool validate;
    bool track_changes;
    bridge_trace_fn_t trace;
    void *trace_ud;
    uint32_t observer_passes;
    uint32_t table_growth;
    uint32_t table_hash_fill;
    uint32_t table_retry;
    uint32_t table_keep;
    int64_t failure_gap;
    bridge_clock_fn_t clock;
    void *clock_ud;
    _Atomic uint64_t clock_last;
    _Atomic uint64_t clock_back;
    say_gap_t clock_gap;
};

void module_discard(bridge_world_t *w, module_t *m);

void module_shut_down(bridge_world_t *w, module_t *m);

void module_free_type(declared_type_t *c);

    #include "say.h"
    #include "schedule.h"
    #include "bridge_inside.h"
    #include "block.h"
    #include "abi.h"

#endif
