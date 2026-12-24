/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_H
    #define BRIDGE_H

    #include <stddef.h>
    #include <stdint.h>

    #include "bridge_export.h"

    #ifdef __cplusplus
extern "C" {
    #endif

typedef struct bridge_world bridge_world_t;

constexpr uint32_t BRIDGE_HOST_ABI = 1;
constexpr uint32_t BRIDGE_IDENTITY_MOST = 127;

static_assert(sizeof(void *) == 8);
static_assert(sizeof(size_t) == 8);

enum bridge_setting_kind : uint8_t {
    BRIDGE_BOOL = 1,
    BRIDGE_INT = 2,
    BRIDGE_FLOAT = 3,
    BRIDGE_STRING = 4,
    BRIDGE_LIST = 5
};

typedef struct bridge_setting_list bridge_setting_list_t;

typedef union {
    bool b;
    int64_t i;
    double f;
    const char *s;
    const bridge_setting_list_t *l;
} bridge_value_t;
static_assert(sizeof(bridge_value_t) == 8);

struct bridge_setting_list {
    enum bridge_setting_kind item;
    uint8_t pad[3];
    uint32_t count;
    const bridge_value_t *items;
};
static_assert(sizeof(bridge_setting_list_t) == 16);
static_assert(alignof(bridge_setting_list_t) == 8);
static_assert(offsetof(bridge_setting_list_t, item) == 0);
static_assert(offsetof(bridge_setting_list_t, pad) == 1);
static_assert(offsetof(bridge_setting_list_t, count) == 4);
static_assert(offsetof(bridge_setting_list_t, items) == 8);

typedef struct {
    const char *key;
    enum bridge_setting_kind kind;
    uint8_t pad[7];
    bridge_value_t v;
} bridge_setting_t;
static_assert(sizeof(bridge_setting_t) == 24);
static_assert(alignof(bridge_setting_t) == 8);
static_assert(offsetof(bridge_setting_t, key) == 0);
static_assert(offsetof(bridge_setting_t, kind) == 8);
static_assert(offsetof(bridge_setting_t, pad) == 9);
static_assert(offsetof(bridge_setting_t, v) == 16);

typedef struct {
    const char *name;
    const char *library;
    const bridge_setting_t *settings;
    uint32_t setting_count;
    uint32_t pad;
} bridge_backend_t;
static_assert(sizeof(bridge_backend_t) == 32);
static_assert(alignof(bridge_backend_t) == 8);
static_assert(offsetof(bridge_backend_t, name) == 0);
static_assert(offsetof(bridge_backend_t, library) == 8);
static_assert(offsetof(bridge_backend_t, settings) == 16);
static_assert(offsetof(bridge_backend_t, setting_count) == 24);
static_assert(offsetof(bridge_backend_t, pad) == 28);

typedef struct {
    uint64_t entities;
    uint32_t tables;
    uint32_t types;
    uint32_t systems;
    uint32_t terms;
    uint32_t modules;
    uint32_t pad;
    uint64_t persistent;
    uint64_t columns;
    int64_t sparse_sets;
    int64_t direct_indexed;
    int64_t references;
    int64_t heap;
    int64_t messages;
} bridge_budget_t;
static_assert(sizeof(bridge_budget_t) == 88);
static_assert(alignof(bridge_budget_t) == 8);
static_assert(offsetof(bridge_budget_t, entities) == 0);
static_assert(offsetof(bridge_budget_t, tables) == 8);
static_assert(offsetof(bridge_budget_t, types) == 12);
static_assert(offsetof(bridge_budget_t, systems) == 16);
static_assert(offsetof(bridge_budget_t, terms) == 20);
static_assert(offsetof(bridge_budget_t, modules) == 24);
static_assert(offsetof(bridge_budget_t, pad) == 28);
static_assert(offsetof(bridge_budget_t, persistent) == 32);
static_assert(offsetof(bridge_budget_t, columns) == 40);
static_assert(offsetof(bridge_budget_t, sparse_sets) == 48);
static_assert(offsetof(bridge_budget_t, direct_indexed) == 56);
static_assert(offsetof(bridge_budget_t, references) == 64);
static_assert(offsetof(bridge_budget_t, heap) == 72);
static_assert(offsetof(bridge_budget_t, messages) == 80);

typedef struct {
    const char *before;
    const char *after;
} bridge_order_t;
static_assert(sizeof(bridge_order_t) == 16);
static_assert(alignof(bridge_order_t) == 8);
static_assert(offsetof(bridge_order_t, before) == 0);
static_assert(offsetof(bridge_order_t, after) == 8);

typedef struct {
    const char *module;
    uint32_t first;
    uint32_t count;
} bridge_range_t;
static_assert(sizeof(bridge_range_t) == 16);
static_assert(alignof(bridge_range_t) == 8);
static_assert(offsetof(bridge_range_t, module) == 0);
static_assert(offsetof(bridge_range_t, first) == 8);
static_assert(offsetof(bridge_range_t, count) == 12);

typedef uint64_t (*bridge_clock_fn_t)(void *ud);

enum bridge_flag : uint8_t {
    BRIDGE_UNSET = 0,
    BRIDGE_TRUE = 1,
    BRIDGE_FALSE = 2
};

typedef struct {
    uint32_t abi;
    uint32_t pad2;
    const bridge_backend_t *backends;
    uint32_t backend_count;
    uint32_t pad0;
    const char *const *phases;
    uint32_t phase_count;
    uint32_t pad1;
    const bridge_order_t *order;
    uint32_t order_count;
    uint32_t threads;
    bridge_budget_t budget;
    enum bridge_flag profile;
    enum bridge_flag validate;
    enum bridge_flag track_changes;
    uint8_t pad3;
    uint32_t observer_passes;
    uint64_t stack;
    uint32_t table_growth;
    uint32_t table_hash_fill;
    uint32_t table_retry;
    uint32_t table_keep;
    const bridge_range_t *ranges;
    uint32_t range_count;
    int32_t failure_gap;
    bridge_clock_fn_t clock;
    void *clock_ud;
} bridge_config_t;
static_assert(sizeof(bridge_config_t) == 208);
static_assert(alignof(bridge_config_t) == 8);
static_assert(offsetof(bridge_config_t, abi) == 0);
static_assert(offsetof(bridge_config_t, pad2) == 4);
static_assert(offsetof(bridge_config_t, backends) == 8);
static_assert(offsetof(bridge_config_t, backend_count) == 16);
static_assert(offsetof(bridge_config_t, pad0) == 20);
static_assert(offsetof(bridge_config_t, phases) == 24);
static_assert(offsetof(bridge_config_t, phase_count) == 32);
static_assert(offsetof(bridge_config_t, pad1) == 36);
static_assert(offsetof(bridge_config_t, order) == 40);
static_assert(offsetof(bridge_config_t, order_count) == 48);
static_assert(offsetof(bridge_config_t, threads) == 52);
static_assert(offsetof(bridge_config_t, budget) == 56);
static_assert(offsetof(bridge_config_t, profile) == 144);
static_assert(offsetof(bridge_config_t, validate) == 145);
static_assert(offsetof(bridge_config_t, track_changes) == 146);
static_assert(offsetof(bridge_config_t, pad3) == 147);
static_assert(offsetof(bridge_config_t, observer_passes) == 148);
static_assert(offsetof(bridge_config_t, stack) == 152);
static_assert(offsetof(bridge_config_t, table_growth) == 160);
static_assert(offsetof(bridge_config_t, table_hash_fill) == 164);
static_assert(offsetof(bridge_config_t, table_retry) == 168);
static_assert(offsetof(bridge_config_t, table_keep) == 172);
static_assert(offsetof(bridge_config_t, ranges) == 176);
static_assert(offsetof(bridge_config_t, range_count) == 184);
static_assert(offsetof(bridge_config_t, failure_gap) == 188);
static_assert(offsetof(bridge_config_t, clock) == 192);
static_assert(offsetof(bridge_config_t, clock_ud) == 200);

typedef struct {
    const char *from;
    const char *to;
} bridge_phase_name_t;
static_assert(sizeof(bridge_phase_name_t) == 16);
static_assert(alignof(bridge_phase_name_t) == 8);
static_assert(offsetof(bridge_phase_name_t, from) == 0);
static_assert(offsetof(bridge_phase_name_t, to) == 8);

enum bridge_on_error : uint8_t {
    BRIDGE_FAIL = 1,
    BRIDGE_SKIP = 2
};

constexpr int64_t BRIDGE_NO_LIMIT = -1;
constexpr int64_t BRIDGE_NONE = -2;

constexpr char BRIDGE_NO_CONFIG[] = "none";

typedef struct {
    const char *identity;
    uint32_t abi;
    enum bridge_flag reloadable;
    enum bridge_flag hot_reload;
    enum bridge_flag pinned;
    enum bridge_on_error on_error;
    int64_t element_limit;
    int64_t max_system_failures;
    int64_t work_limit;
    int64_t memory_limit;
    int64_t init_timeout;
    int64_t reload_timeout;
    int64_t shutdown_timeout;
    uint8_t log_level;
    uint8_t split;
    uint8_t pad1[2];
    uint32_t scratch;
    uint32_t log_ring;
    uint32_t spans;
    int64_t spawns;
    int64_t persistent;
    int64_t changes;
    const char *const *read;
    uint32_t read_count;
    uint32_t pad2;
    const char *const *write;
    uint32_t write_count;
    uint32_t pad3;
    const char *config;
    const bridge_setting_t *settings;
    uint32_t setting_count;
    uint32_t pad4;
    const bridge_phase_name_t *phases;
    uint32_t phase_count;
    uint32_t pad5;
    const char *const *losses;
    int64_t loss_count;
} bridge_module_config_t;
static_assert(sizeof(bridge_module_config_t) == 200);
static_assert(alignof(bridge_module_config_t) == 8);
static_assert(offsetof(bridge_module_config_t, identity) == 0);
static_assert(offsetof(bridge_module_config_t, abi) == 8);
static_assert(offsetof(bridge_module_config_t, reloadable) == 12);
static_assert(offsetof(bridge_module_config_t, hot_reload) == 13);
static_assert(offsetof(bridge_module_config_t, pinned) == 14);
static_assert(offsetof(bridge_module_config_t, on_error) == 15);
static_assert(offsetof(bridge_module_config_t, element_limit) == 16);
static_assert(offsetof(bridge_module_config_t, max_system_failures) == 24);
static_assert(offsetof(bridge_module_config_t, work_limit) == 32);
static_assert(offsetof(bridge_module_config_t, memory_limit) == 40);
static_assert(offsetof(bridge_module_config_t, init_timeout) == 48);
static_assert(offsetof(bridge_module_config_t, reload_timeout) == 56);
static_assert(offsetof(bridge_module_config_t, shutdown_timeout) == 64);
static_assert(offsetof(bridge_module_config_t, log_level) == 72);
static_assert(offsetof(bridge_module_config_t, split) == 73);
static_assert(offsetof(bridge_module_config_t, pad1) == 74);
static_assert(offsetof(bridge_module_config_t, scratch) == 76);
static_assert(offsetof(bridge_module_config_t, log_ring) == 80);
static_assert(offsetof(bridge_module_config_t, spans) == 84);
static_assert(offsetof(bridge_module_config_t, spawns) == 88);
static_assert(offsetof(bridge_module_config_t, persistent) == 96);
static_assert(offsetof(bridge_module_config_t, changes) == 104);
static_assert(offsetof(bridge_module_config_t, read) == 112);
static_assert(offsetof(bridge_module_config_t, read_count) == 120);
static_assert(offsetof(bridge_module_config_t, pad2) == 124);
static_assert(offsetof(bridge_module_config_t, write) == 128);
static_assert(offsetof(bridge_module_config_t, write_count) == 136);
static_assert(offsetof(bridge_module_config_t, pad3) == 140);
static_assert(offsetof(bridge_module_config_t, config) == 144);
static_assert(offsetof(bridge_module_config_t, settings) == 152);
static_assert(offsetof(bridge_module_config_t, setting_count) == 160);
static_assert(offsetof(bridge_module_config_t, pad4) == 164);
static_assert(offsetof(bridge_module_config_t, phases) == 168);
static_assert(offsetof(bridge_module_config_t, phase_count) == 176);
static_assert(offsetof(bridge_module_config_t, pad5) == 180);
static_assert(offsetof(bridge_module_config_t, losses) == 184);
static_assert(offsetof(bridge_module_config_t, loss_count) == 192);

typedef struct {
    bridge_module_config_t cfg;
    const char *backend;
    const void *bytes;
    size_t len;
    const char *path;
} bridge_artifact_t;
static_assert(sizeof(bridge_artifact_t) == 232);
static_assert(alignof(bridge_artifact_t) == 8);
static_assert(offsetof(bridge_artifact_t, cfg) == 0);
static_assert(offsetof(bridge_artifact_t, backend) == 200);
static_assert(offsetof(bridge_artifact_t, bytes) == 208);
static_assert(offsetof(bridge_artifact_t, len) == 216);
static_assert(offsetof(bridge_artifact_t, path) == 224);

typedef struct {
    const char *identity;
    const char *system;
    const char *text;
    uint32_t len;
    uint32_t barriers;
    uint32_t place;
    uint32_t arg[2];
    uint8_t level;
    uint8_t pad[3];
} bridge_record_t;
static_assert(sizeof(bridge_record_t) == 48);
static_assert(alignof(bridge_record_t) == 8);
static_assert(offsetof(bridge_record_t, identity) == 0);
static_assert(offsetof(bridge_record_t, system) == 8);
static_assert(offsetof(bridge_record_t, text) == 16);
static_assert(offsetof(bridge_record_t, len) == 24);
static_assert(offsetof(bridge_record_t, barriers) == 28);
static_assert(offsetof(bridge_record_t, place) == 32);
static_assert(offsetof(bridge_record_t, arg) == 36);
static_assert(offsetof(bridge_record_t, level) == 44);
static_assert(offsetof(bridge_record_t, pad) == 45);

enum bridge_level : uint8_t {
    BRIDGE_ERR = 3,
    BRIDGE_WARN = 4,
    BRIDGE_NOTICE = 5,
    BRIDGE_INFO = 6,
    BRIDGE_DEBUG = 7
};

constexpr uint8_t BRIDGE_LEVEL_MOST = 7;

typedef void (*bridge_sink_fn_t)(void *ud, const bridge_record_t *r);

enum bridge_state : uint8_t {
    BRIDGE_RUNNING = 1,
    BRIDGE_STOPPED = 2
};

typedef struct {
    const char *identity;
    enum bridge_state state;
    uint8_t split;
    uint8_t pad[6];
} bridge_module_info_t;
static_assert(sizeof(bridge_module_info_t) == 16);
static_assert(alignof(bridge_module_info_t) == 8);
static_assert(offsetof(bridge_module_info_t, identity) == 0);
static_assert(offsetof(bridge_module_info_t, state) == 8);
static_assert(offsetof(bridge_module_info_t, split) == 9);
static_assert(offsetof(bridge_module_info_t, pad) == 10);

typedef struct {
    const char *name;
    uint64_t calls;
    uint64_t nanos;
} bridge_profile_row_t;
static_assert(sizeof(bridge_profile_row_t) == 24);
static_assert(alignof(bridge_profile_row_t) == 8);
static_assert(offsetof(bridge_profile_row_t, name) == 0);
static_assert(offsetof(bridge_profile_row_t, calls) == 8);
static_assert(offsetof(bridge_profile_row_t, nanos) == 16);

enum bridge_trace_step : uint8_t {
    BRIDGE_TRACE_BEGIN = 1,
    BRIDGE_TRACE_END = 2
};

typedef struct {
    const char *name;
    uint32_t name_len;
    enum bridge_trace_step step;
    uint8_t observer;
    uint8_t barrier;
    uint8_t pad;
} bridge_trace_t;
static_assert(sizeof(bridge_trace_t) == 16);
static_assert(alignof(bridge_trace_t) == 8);
static_assert(offsetof(bridge_trace_t, name) == 0);
static_assert(offsetof(bridge_trace_t, name_len) == 8);
static_assert(offsetof(bridge_trace_t, step) == 12);
static_assert(offsetof(bridge_trace_t, observer) == 13);
static_assert(offsetof(bridge_trace_t, barrier) == 14);
static_assert(offsetof(bridge_trace_t, pad) == 15);

typedef void (*bridge_trace_fn_t)(void *ud, const bridge_trace_t *t);

typedef struct {
    const char *identity;
    uint64_t persistent;
    uint32_t systems;
    uint32_t observers;
    uint32_t entities;
    uint32_t spans;
    uint32_t spans_peak;
    uint32_t pad;
} bridge_module_usage_row_t;
static_assert(sizeof(bridge_module_usage_row_t) == 40);
static_assert(alignof(bridge_module_usage_row_t) == 8);
static_assert(offsetof(bridge_module_usage_row_t, identity) == 0);
static_assert(offsetof(bridge_module_usage_row_t, persistent) == 8);
static_assert(offsetof(bridge_module_usage_row_t, systems) == 16);
static_assert(offsetof(bridge_module_usage_row_t, observers) == 20);
static_assert(offsetof(bridge_module_usage_row_t, entities) == 24);
static_assert(offsetof(bridge_module_usage_row_t, spans) == 28);
static_assert(offsetof(bridge_module_usage_row_t, spans_peak) == 32);
static_assert(offsetof(bridge_module_usage_row_t, pad) == 36);

typedef struct {
    void *at;
    uint64_t len;
} bridge_buffer_t;
static_assert(sizeof(bridge_buffer_t) == 16);
static_assert(alignof(bridge_buffer_t) == 8);
static_assert(offsetof(bridge_buffer_t, at) == 0);
static_assert(offsetof(bridge_buffer_t, len) == 8);

typedef struct {
    uint32_t table;
    uint32_t rows;
    const uint64_t *ids;
    uint8_t kept;
    uint8_t pad[7];
} bridge_table_row_t;
static_assert(sizeof(bridge_table_row_t) == 24);
static_assert(alignof(bridge_table_row_t) == 8);
static_assert(offsetof(bridge_table_row_t, table) == 0);
static_assert(offsetof(bridge_table_row_t, rows) == 4);
static_assert(offsetof(bridge_table_row_t, ids) == 8);
static_assert(offsetof(bridge_table_row_t, kept) == 16);
static_assert(offsetof(bridge_table_row_t, pad) == 17);

typedef struct {
    const void *base;
    const uint64_t *bits;
    uint32_t stride;
    uint32_t rows;
} bridge_column_t;
static_assert(sizeof(bridge_column_t) == 24);
static_assert(alignof(bridge_column_t) == 8);
static_assert(offsetof(bridge_column_t, base) == 0);
static_assert(offsetof(bridge_column_t, bits) == 8);
static_assert(offsetof(bridge_column_t, stride) == 16);
static_assert(offsetof(bridge_column_t, rows) == 20);

typedef struct {
    uint64_t id;
    const void *value;
} bridge_cell_t;
static_assert(sizeof(bridge_cell_t) == 16);
static_assert(alignof(bridge_cell_t) == 8);
static_assert(offsetof(bridge_cell_t, id) == 0);
static_assert(offsetof(bridge_cell_t, value) == 8);

typedef struct {
    const char *identity;
    const char *name;
    const char *phase;
    uint32_t events;
    uint32_t terms;
    uint32_t level;
    uint32_t slices;
} bridge_system_row_t;
static_assert(sizeof(bridge_system_row_t) == 40);
static_assert(alignof(bridge_system_row_t) == 8);
static_assert(offsetof(bridge_system_row_t, identity) == 0);
static_assert(offsetof(bridge_system_row_t, name) == 8);
static_assert(offsetof(bridge_system_row_t, phase) == 16);
static_assert(offsetof(bridge_system_row_t, events) == 24);
static_assert(offsetof(bridge_system_row_t, terms) == 28);
static_assert(offsetof(bridge_system_row_t, level) == 32);
static_assert(offsetof(bridge_system_row_t, slices) == 36);

typedef struct {
    uint32_t type;
    uint8_t access;
    uint8_t oper;
    uint16_t pad;
} bridge_system_term_t;
static_assert(sizeof(bridge_system_term_t) == 8);
static_assert(alignof(bridge_system_term_t) == 4);
static_assert(offsetof(bridge_system_term_t, type) == 0);
static_assert(offsetof(bridge_system_term_t, access) == 4);
static_assert(offsetof(bridge_system_term_t, oper) == 5);
static_assert(offsetof(bridge_system_term_t, pad) == 6);

typedef struct {
    const bridge_system_term_t *terms;
    uint32_t count;
    uint32_t pad;
} bridge_match_t;
static_assert(sizeof(bridge_match_t) == 16);
static_assert(alignof(bridge_match_t) == 8);
static_assert(offsetof(bridge_match_t, terms) == 0);
static_assert(offsetof(bridge_match_t, count) == 8);
static_assert(offsetof(bridge_match_t, pad) == 12);

typedef struct {
    const bridge_buffer_t *was;
    uint32_t was_count;
    uint32_t len;
    const void *bytes;
    bridge_buffer_t out;
    bridge_buffer_t lost;
} bridge_relay_t;
static_assert(sizeof(bridge_relay_t) == 56);
static_assert(alignof(bridge_relay_t) == 8);
static_assert(offsetof(bridge_relay_t, was) == 0);
static_assert(offsetof(bridge_relay_t, was_count) == 8);
static_assert(offsetof(bridge_relay_t, len) == 12);
static_assert(offsetof(bridge_relay_t, bytes) == 16);
static_assert(offsetof(bridge_relay_t, out) == 24);
static_assert(offsetof(bridge_relay_t, lost) == 40);

enum bridge_edit_kind : uint32_t {
    BRIDGE_EDIT_ATTACH = 1,
    BRIDGE_EDIT_DETACH = 2,
    BRIDGE_EDIT_DESTROY = 3,
    BRIDGE_EDIT_TOGGLE = 4,
    BRIDGE_EDIT_SEND = 5
};

typedef struct {
    enum bridge_edit_kind kind;
    uint32_t type;
    uint64_t id;
    const void *value;
} bridge_edit_t;
static_assert(sizeof(bridge_edit_t) == 24);
static_assert(alignof(bridge_edit_t) == 8);
static_assert(offsetof(bridge_edit_t, kind) == 0);
static_assert(offsetof(bridge_edit_t, type) == 4);
static_assert(offsetof(bridge_edit_t, id) == 8);
static_assert(offsetof(bridge_edit_t, value) == 16);


BRIDGE_API [[nodiscard]] bridge_world_t *bridge_create(
    const bridge_config_t *cfg, bridge_sink_fn_t sink, void *ud);

BRIDGE_API [[nodiscard]] int bridge_destroy(bridge_world_t *w);

BRIDGE_API [[nodiscard]] int bridge_load(bridge_world_t *w,
    const bridge_artifact_t *a);

BRIDGE_API [[nodiscard]] int bridge_unload(bridge_world_t *w,
    const char *identity);

BRIDGE_API [[nodiscard]] int bridge_reload(bridge_world_t *w,
    const bridge_artifact_t *artifacts, uint32_t count);

BRIDGE_API int bridge_list_modules(bridge_world_t *w, bridge_module_info_t *out,
    int max);

BRIDGE_API int bridge_profile(bridge_world_t *w, bridge_profile_row_t *out,
    int max);

BRIDGE_API int bridge_usage(bridge_world_t *w, bridge_budget_t *used,
    bridge_budget_t *most);

BRIDGE_API int bridge_module_usage(bridge_world_t *w,
    bridge_module_usage_row_t *out, int max);

BRIDGE_API [[nodiscard]] int bridge_run_phase(bridge_world_t *w,
    const char *name);

BRIDGE_API [[nodiscard]] int bridge_set_order(bridge_world_t *w,
    const bridge_order_t *pairs, uint32_t count);

BRIDGE_API int bridge_set_trace(bridge_world_t *w, bridge_trace_fn_t fn,
    void *ud);

BRIDGE_API int64_t bridge_describe(bridge_world_t *w, const char *name,
    uint32_t index, bridge_buffer_t out);

BRIDGE_API int bridge_count_types(bridge_world_t *w);

BRIDGE_API int bridge_list_tables(bridge_world_t *w, bridge_table_row_t *out,
    int max);

BRIDGE_API int bridge_table_types(bridge_world_t *w, uint32_t table,
    uint32_t *out, int max);

BRIDGE_API int bridge_read_column(bridge_world_t *w, uint32_t table,
    uint32_t type, bridge_column_t *out);

BRIDGE_API int bridge_read_cells(bridge_world_t *w, uint32_t type,
    bridge_cell_t *out, int max);

constexpr int BRIDGE_READ_OFF = 2;
constexpr int BRIDGE_READ_DEAD = 3;

BRIDGE_API int bridge_read_value(bridge_world_t *w, uint64_t id,
    uint32_t type, bridge_buffer_t out);

BRIDGE_API int bridge_read_messages(bridge_world_t *w, uint32_t type,
    void *out, uint32_t len);

typedef struct {
    uint64_t id;
    uint32_t type;
    uint32_t field;
} bridge_list_ref_t;
static_assert(sizeof(bridge_list_ref_t) == 16);
static_assert(alignof(bridge_list_ref_t) == 8);
static_assert(offsetof(bridge_list_ref_t, id) == 0);
static_assert(offsetof(bridge_list_ref_t, type) == 8);
static_assert(offsetof(bridge_list_ref_t, field) == 12);

BRIDGE_API int64_t bridge_read_list(bridge_world_t *w, bridge_list_ref_t ref,
    const void **items, uint32_t *room);

constexpr uint32_t BRIDGE_CHANGED_ROWS = UINT32_MAX;

typedef struct {
    uint32_t table;
    uint32_t type;
} bridge_changed_t;
static_assert(sizeof(bridge_changed_t) == 8);
static_assert(alignof(bridge_changed_t) == 4);
static_assert(offsetof(bridge_changed_t, table) == 0);
static_assert(offsetof(bridge_changed_t, type) == 4);

BRIDGE_API int64_t bridge_read_tick(bridge_world_t *w);

BRIDGE_API int bridge_read_changes(bridge_world_t *w, uint32_t since,
    bridge_changed_t *out, int max);

BRIDGE_API int64_t bridge_take_image(bridge_world_t *w, bridge_buffer_t out);

BRIDGE_API int64_t bridge_take_delta(bridge_world_t *w, uint32_t since,
    bridge_buffer_t out);

BRIDGE_API int bridge_checksum(bridge_world_t *w, uint64_t *out);

BRIDGE_API int bridge_apply_image(bridge_world_t *w, const void *at,
    uint64_t len);

BRIDGE_API int bridge_seed_image(bridge_world_t *w, const void *at,
    uint64_t len);

BRIDGE_API int bridge_list_systems(bridge_world_t *w, bridge_system_row_t *out,
    int max);

BRIDGE_API int bridge_system_terms(bridge_world_t *w, uint32_t system,
    bridge_system_term_t *out, int max);

BRIDGE_API int bridge_system_after(bridge_world_t *w, uint32_t system,
    uint32_t *out, int max);

BRIDGE_API int bridge_set_system(bridge_world_t *w, uint32_t system, bool on);

BRIDGE_API int bridge_system_on(bridge_world_t *w, uint32_t system);

BRIDGE_API int bridge_match(bridge_world_t *w, const bridge_match_t *query,
    uint64_t *out, int max);

BRIDGE_API int64_t bridge_relay(bridge_world_t *w, const bridge_relay_t *r);

BRIDGE_API [[nodiscard]] int bridge_spawn(bridge_world_t *w,
    const char *identity, uint64_t *ids, uint32_t count);

BRIDGE_API [[nodiscard]] int bridge_spawn_at(bridge_world_t *w,
    const uint64_t *ids, uint32_t count);

BRIDGE_API [[nodiscard]] int bridge_spawn_in(bridge_world_t *w,
    uint32_t range, uint64_t *ids, uint32_t count);

BRIDGE_API int64_t bridge_alloc(bridge_world_t *w, const char *identity,
    const void *bytes, uint32_t len);

constexpr int BRIDGE_WRITE_SKIPPED = 2;

BRIDGE_API [[nodiscard]] int bridge_write(bridge_world_t *w,
    const char *identity, const bridge_edit_t *edits, uint32_t count);

    #ifdef __cplusplus
}
    #endif

#endif
