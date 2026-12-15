/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_ABI_H
    #define BRIDGE_ABI_H

    #include <stddef.h>
    #include <stdint.h>

    #ifdef __cplusplus
extern "C" {
    #endif

constexpr uint32_t BRIDGE_ABI = 1;

constexpr int32_t BRIDGE_END = INT32_MAX;
constexpr int32_t BRIDGE_AGAIN = INT32_MAX - 1;

constexpr char BRIDGE_NAMESPACE[] = "bridge";
constexpr char BRIDGE_SHARED[] = "shared";
constexpr char BRIDGE_PRIVATE[] = "private";

enum bridge_kind : uint32_t {
    BRIDGE_STRUCT = 1,
    BRIDGE_ENUM = 2,
    BRIDGE_BITMASK = 3,
    BRIDGE_TAG = 4
};

constexpr uint32_t BRIDGE_CARRIED = 1;
constexpr uint32_t BRIDGE_EMPTY_COLUMN = 16;

enum bridge_on_unload : uint32_t {
    BRIDGE_STRIP = 1,
    BRIDGE_SWEEP = 2,
    BRIDGE_DELETE = 3
};

enum bridge_on_destroy : uint32_t {
    BRIDGE_ON_DESTROY_REMOVE = 1,
    BRIDGE_ON_DESTROY_KEEP = 2
};

enum bridge_on_clone : uint32_t {
    BRIDGE_ON_CLONE_COPY = 1,
    BRIDGE_ON_CLONE_SKIP = 2
};

enum bridge_storage : uint32_t {
    BRIDGE_TABLE = 1,
    BRIDGE_SPARSE_SET = 2,
    BRIDGE_TOGGLE = 3,
    BRIDGE_DIRECT_INDEXED = 4,
    BRIDGE_SINGLETON = 5,
    BRIDGE_MESSAGE = 6
};

enum bridge_access : uint8_t {
    BRIDGE_READ = 1,
    BRIDGE_WRITE = 2
};

enum bridge_oper : uint8_t {
    BRIDGE_AND = 1,
    BRIDGE_NOT = 2,
    BRIDGE_OPTIONAL = 3,
    BRIDGE_CHANGED = 4,
    BRIDGE_OR = 5,
    BRIDGE_TARGET_AND = 6,
    BRIDGE_TARGET_NOT = 7
};

enum bridge_idle : uint32_t {
    BRIDGE_IDLE_RUN = 1,
    BRIDGE_IDLE_SKIP = 2
};

enum bridge_run : uint32_t {
    BRIDGE_RUN_SHARED = 1,
    BRIDGE_RUN_EXCLUSIVE = 2,
    BRIDGE_RUN_SPLIT = 3,
    BRIDGE_RUN_PINNED = 4
};

typedef struct {
    uint32_t slot;
    enum bridge_access access;
    enum bridge_oper oper;
    uint16_t field;
} bridge_term_t;
static_assert(sizeof(bridge_term_t) == 8);
static_assert(alignof(bridge_term_t) == 4);
static_assert(offsetof(bridge_term_t, slot) == 0);
static_assert(offsetof(bridge_term_t, access) == 4);
static_assert(offsetof(bridge_term_t, oper) == 5);
static_assert(offsetof(bridge_term_t, field) == 6);

enum bridge_event : uint32_t {
    BRIDGE_ON_ENTER = 1,
    BRIDGE_ON_ATTACH = 2,
    BRIDGE_ON_LEAVE = 4,
    BRIDGE_ON_MESSAGE = 8
};

typedef struct {
    uint64_t id;
    enum bridge_event events;
    uint32_t removed;
} bridge_trigger_t;
static_assert(sizeof(bridge_trigger_t) == 16);
static_assert(alignof(bridge_trigger_t) == 8);
static_assert(offsetof(bridge_trigger_t, id) == 0);
static_assert(offsetof(bridge_trigger_t, events) == 8);
static_assert(offsetof(bridge_trigger_t, removed) == 12);

typedef struct {
    uint32_t struct_size;
    uint32_t name;
    uint32_t name_len;
    enum bridge_kind kind;
    uint32_t size;
    uint32_t align;
    uint32_t desc;
    uint32_t desc_len;
    enum bridge_on_unload on_unload;
    enum bridge_storage storage;
    enum bridge_on_destroy on_destroy;
    enum bridge_on_clone on_clone;
} bridge_declaration_t;
static_assert(sizeof(bridge_declaration_t) == 48);
static_assert(alignof(bridge_declaration_t) == 4);
static_assert(offsetof(bridge_declaration_t, struct_size) == 0);
static_assert(offsetof(bridge_declaration_t, name) == 4);
static_assert(offsetof(bridge_declaration_t, name_len) == 8);
static_assert(offsetof(bridge_declaration_t, kind) == 12);
static_assert(offsetof(bridge_declaration_t, size) == 16);
static_assert(offsetof(bridge_declaration_t, align) == 20);
static_assert(offsetof(bridge_declaration_t, desc) == 24);
static_assert(offsetof(bridge_declaration_t, desc_len) == 28);
static_assert(offsetof(bridge_declaration_t, on_unload) == 32);
static_assert(offsetof(bridge_declaration_t, storage) == 36);
static_assert(offsetof(bridge_declaration_t, on_destroy) == 40);
static_assert(offsetof(bridge_declaration_t, on_clone) == 44);

typedef struct {
    uint32_t struct_size;
    uint32_t name;
    uint32_t name_len;
    uint32_t phase;
    uint32_t phase_len;
    uint32_t terms;
    uint32_t term_count;
    uint32_t changes;
    uint32_t change_count;
    uint32_t before;
    uint32_t before_count;
    enum bridge_idle idle;
    enum bridge_run run;
} bridge_system_statement_t;
static_assert(sizeof(bridge_system_statement_t) == 52);
static_assert(alignof(bridge_system_statement_t) == 4);
static_assert(offsetof(bridge_system_statement_t, struct_size) == 0);
static_assert(offsetof(bridge_system_statement_t, name) == 4);
static_assert(offsetof(bridge_system_statement_t, name_len) == 8);
static_assert(offsetof(bridge_system_statement_t, phase) == 12);
static_assert(offsetof(bridge_system_statement_t, phase_len) == 16);
static_assert(offsetof(bridge_system_statement_t, terms) == 20);
static_assert(offsetof(bridge_system_statement_t, term_count) == 24);
static_assert(offsetof(bridge_system_statement_t, changes) == 28);
static_assert(offsetof(bridge_system_statement_t, change_count) == 32);
static_assert(offsetof(bridge_system_statement_t, before) == 36);
static_assert(offsetof(bridge_system_statement_t, before_count) == 40);
static_assert(offsetof(bridge_system_statement_t, idle) == 44);
static_assert(offsetof(bridge_system_statement_t, run) == 48);

typedef struct {
    uint32_t struct_size;
    uint32_t name;
    uint32_t name_len;
    enum bridge_event events;
    uint32_t terms;
    uint32_t term_count;
    uint32_t changes;
    uint32_t change_count;
    uint32_t before;
    uint32_t before_count;
} bridge_observer_statement_t;
static_assert(sizeof(bridge_observer_statement_t) == 40);
static_assert(alignof(bridge_observer_statement_t) == 4);
static_assert(offsetof(bridge_observer_statement_t, struct_size) == 0);
static_assert(offsetof(bridge_observer_statement_t, name) == 4);
static_assert(offsetof(bridge_observer_statement_t, name_len) == 8);
static_assert(offsetof(bridge_observer_statement_t, events) == 12);
static_assert(offsetof(bridge_observer_statement_t, terms) == 16);
static_assert(offsetof(bridge_observer_statement_t, term_count) == 20);
static_assert(offsetof(bridge_observer_statement_t, changes) == 24);
static_assert(offsetof(bridge_observer_statement_t, change_count) == 28);
static_assert(offsetof(bridge_observer_statement_t, before) == 32);
static_assert(offsetof(bridge_observer_statement_t, before_count) == 36);

typedef struct {
    uint32_t struct_size;
    uint32_t name;
    uint32_t name_len;
    uint32_t index;
    uint32_t out;
    uint32_t out_len;
} bridge_lookup_t;
static_assert(sizeof(bridge_lookup_t) == 24);
static_assert(alignof(bridge_lookup_t) == 4);
static_assert(offsetof(bridge_lookup_t, struct_size) == 0);
static_assert(offsetof(bridge_lookup_t, name) == 4);
static_assert(offsetof(bridge_lookup_t, name_len) == 8);
static_assert(offsetof(bridge_lookup_t, index) == 12);
static_assert(offsetof(bridge_lookup_t, out) == 16);
static_assert(offsetof(bridge_lookup_t, out_len) == 20);

typedef struct {
    uint32_t struct_size;
    uint32_t slot;
    uint64_t target;
    uint32_t out;
    uint32_t out_len;
} bridge_holders_t;
static_assert(sizeof(bridge_holders_t) == 24);
static_assert(alignof(bridge_holders_t) == 8);
static_assert(offsetof(bridge_holders_t, struct_size) == 0);
static_assert(offsetof(bridge_holders_t, slot) == 4);
static_assert(offsetof(bridge_holders_t, target) == 8);
static_assert(offsetof(bridge_holders_t, out) == 16);
static_assert(offsetof(bridge_holders_t, out_len) == 20);

typedef struct {
    uint32_t struct_size;
    uint32_t count;
    uint32_t from;
    uint32_t out;
} bridge_clone_t;
static_assert(sizeof(bridge_clone_t) == 16);
static_assert(alignof(bridge_clone_t) == 4);
static_assert(offsetof(bridge_clone_t, struct_size) == 0);
static_assert(offsetof(bridge_clone_t, count) == 4);
static_assert(offsetof(bridge_clone_t, from) == 8);
static_assert(offsetof(bridge_clone_t, out) == 12);

typedef struct {
    uint32_t struct_size;
    uint32_t slot;
    uint64_t id;
    uint32_t field;
    uint32_t room;
} bridge_resize_t;
static_assert(sizeof(bridge_resize_t) == 24);
static_assert(alignof(bridge_resize_t) == 8);
static_assert(offsetof(bridge_resize_t, struct_size) == 0);
static_assert(offsetof(bridge_resize_t, slot) == 4);
static_assert(offsetof(bridge_resize_t, id) == 8);
static_assert(offsetof(bridge_resize_t, field) == 16);
static_assert(offsetof(bridge_resize_t, room) == 20);

enum bridge_field_kind : uint32_t {
    BRIDGE_FIELD_BOOL = 1,
    BRIDGE_FIELD_CHAR = 2,
    BRIDGE_FIELD_INT8 = 3,
    BRIDGE_FIELD_UINT8 = 4,
    BRIDGE_FIELD_INT16 = 5,
    BRIDGE_FIELD_UINT16 = 6,
    BRIDGE_FIELD_INT32 = 7,
    BRIDGE_FIELD_UINT32 = 8,
    BRIDGE_FIELD_INT64 = 9,
    BRIDGE_FIELD_UINT64 = 10,
    BRIDGE_FIELD_FLOAT = 11,
    BRIDGE_FIELD_DOUBLE = 12,
    BRIDGE_FIELD_ENUM = 13,
    BRIDGE_FIELD_BITMASK = 14,
    BRIDGE_FIELD_TEXT = 15,
    BRIDGE_FIELD_STRUCT = 16,
    BRIDGE_FIELD_REF_KEEP = 17,
    BRIDGE_FIELD_REF_CLEAR = 18,
    BRIDGE_FIELD_REF_CASCADE = 19,
    BRIDGE_FIELD_LIST = 20
};

typedef struct {
    uint32_t struct_size;
    uint32_t name;
    uint32_t name_len;
    enum bridge_kind kind;
    uint32_t size;
    uint32_t align;
    uint32_t desc;
    uint32_t desc_len;
    enum bridge_on_unload on_unload;
    enum bridge_storage storage;
    enum bridge_on_destroy on_destroy;
} bridge_declared_t;
static_assert(sizeof(bridge_declared_t) == 44);
static_assert(alignof(bridge_declared_t) == 4);
static_assert(offsetof(bridge_declared_t, on_destroy) == 40);

typedef struct {
    bridge_declared_t declaration;
    uint32_t fields;
    uint32_t field_count;
    uint32_t constants;
    uint32_t constant_count;
    enum bridge_on_clone on_clone;
} bridge_description_t;
static_assert(sizeof(bridge_description_t) == 64);
static_assert(alignof(bridge_description_t) == 4);
static_assert(offsetof(bridge_description_t, declaration) == 0);
static_assert(offsetof(bridge_description_t, fields) == 44);
static_assert(offsetof(bridge_description_t, field_count) == 48);
static_assert(offsetof(bridge_description_t, constants) == 52);
static_assert(offsetof(bridge_description_t, constant_count) == 56);
static_assert(offsetof(bridge_description_t, on_clone) == 60);

typedef struct {
    uint32_t name;
    uint32_t name_len;
    uint32_t offset;
    uint32_t count;
    enum bridge_field_kind kind;
    uint32_t type;
    uint32_t type_len;
} bridge_field_t;
static_assert(sizeof(bridge_field_t) == 28);
static_assert(alignof(bridge_field_t) == 4);
static_assert(offsetof(bridge_field_t, name) == 0);
static_assert(offsetof(bridge_field_t, name_len) == 4);
static_assert(offsetof(bridge_field_t, offset) == 8);
static_assert(offsetof(bridge_field_t, count) == 12);
static_assert(offsetof(bridge_field_t, kind) == 16);
static_assert(offsetof(bridge_field_t, type) == 20);
static_assert(offsetof(bridge_field_t, type_len) == 24);

typedef struct {
    int64_t value;
    uint32_t name;
    uint32_t name_len;
} bridge_constant_t;
static_assert(sizeof(bridge_constant_t) == 16);
static_assert(alignof(bridge_constant_t) == 8);
static_assert(offsetof(bridge_constant_t, value) == 0);
static_assert(offsetof(bridge_constant_t, name) == 8);
static_assert(offsetof(bridge_constant_t, name_len) == 12);

constexpr uint32_t BRIDGE_ZEROED = UINT32_MAX;
constexpr uint32_t BRIDGE_NO_SLOT = UINT32_MAX;

typedef struct {
    uint32_t abi;
    uint32_t scratch;
    uint32_t scratch_len;
    uint32_t scratch_used;
    uint32_t ring;
    uint32_t ring_len;
    uint32_t ring_head;
    uint32_t ring_tail;
    uint32_t queries;
    uint32_t column_base;
    uint32_t types;
    uint32_t tables;
    uint32_t entity_index;
    uint32_t entities;
    uint32_t barriers;
    uint32_t place;
    uint32_t system;
    uint32_t observer;
    uint32_t log_level;
    uint32_t observers;
    uint32_t kept;
    uint32_t rows;
    uint32_t blocks;
    uint32_t stride;
    uint32_t write;
    uint32_t kind;
    uint32_t owned;
    uint32_t arena_lo;
    uint32_t arena_hi;
    uint32_t changes_left;
    uint32_t settings;
    uint32_t setting_count;
    uint32_t access;
    uint32_t size;
    uint32_t heap_lo;
    uint32_t heap_hi;
    uint32_t lists;
} bridge_header_t;
static_assert(sizeof(bridge_header_t) == 148);
static_assert(alignof(bridge_header_t) == 4);
static_assert(offsetof(bridge_header_t, abi) == 0);
static_assert(offsetof(bridge_header_t, scratch) == 4);
static_assert(offsetof(bridge_header_t, scratch_len) == 8);
static_assert(offsetof(bridge_header_t, scratch_used) == 12);
static_assert(offsetof(bridge_header_t, ring) == 16);
static_assert(offsetof(bridge_header_t, ring_len) == 20);
static_assert(offsetof(bridge_header_t, ring_head) == 24);
static_assert(offsetof(bridge_header_t, ring_tail) == 28);
static_assert(offsetof(bridge_header_t, queries) == 32);
static_assert(offsetof(bridge_header_t, column_base) == 36);
static_assert(offsetof(bridge_header_t, types) == 40);
static_assert(offsetof(bridge_header_t, tables) == 44);
static_assert(offsetof(bridge_header_t, entity_index) == 48);
static_assert(offsetof(bridge_header_t, entities) == 52);
static_assert(offsetof(bridge_header_t, barriers) == 56);
static_assert(offsetof(bridge_header_t, place) == 60);
static_assert(offsetof(bridge_header_t, system) == 64);
static_assert(offsetof(bridge_header_t, observer) == 68);
static_assert(offsetof(bridge_header_t, log_level) == 72);
static_assert(offsetof(bridge_header_t, observers) == 76);
static_assert(offsetof(bridge_header_t, kept) == 80);
static_assert(offsetof(bridge_header_t, rows) == 84);
static_assert(offsetof(bridge_header_t, blocks) == 88);
static_assert(offsetof(bridge_header_t, stride) == 92);
static_assert(offsetof(bridge_header_t, write) == 96);
static_assert(offsetof(bridge_header_t, kind) == 100);
static_assert(offsetof(bridge_header_t, owned) == 104);
static_assert(offsetof(bridge_header_t, arena_lo) == 108);
static_assert(offsetof(bridge_header_t, arena_hi) == 112);
static_assert(offsetof(bridge_header_t, changes_left) == 116);
static_assert(offsetof(bridge_header_t, settings) == 120);
static_assert(offsetof(bridge_header_t, setting_count) == 124);
static_assert(offsetof(bridge_header_t, access) == 128);
static_assert(offsetof(bridge_header_t, size) == 132);
static_assert(offsetof(bridge_header_t, heap_lo) == 136);
static_assert(offsetof(bridge_header_t, heap_hi) == 140);
static_assert(offsetof(bridge_header_t, lists) == 144);

typedef struct {
    uint16_t slice;
    uint16_t slices;
} bridge_slice_t;
static_assert(sizeof(bridge_slice_t) == 4);
static_assert(alignof(bridge_slice_t) == 2);
static_assert(offsetof(bridge_slice_t, slice) == 0);
static_assert(offsetof(bridge_slice_t, slices) == 2);

constexpr uint32_t BRIDGE_SLICE_AT = sizeof(bridge_header_t);
constexpr uint32_t BRIDGE_HEADER_SPLIT = BRIDGE_SLICE_AT
    + sizeof(bridge_slice_t);

enum bridge_given_kind : uint32_t {
    BRIDGE_GIVEN_BOOL = 1,
    BRIDGE_GIVEN_INT = 2,
    BRIDGE_GIVEN_FLOAT = 3,
    BRIDGE_GIVEN_TEXT = 4,
    BRIDGE_GIVEN_LIST = 5
};

typedef union {
    uint64_t b;
    int64_t i;
    double f;
    struct {
        uint32_t at;
        uint32_t len;
    } text;
    struct {
        uint32_t at;
        uint32_t count;
    } list;
} bridge_given_value_t;
static_assert(sizeof(bridge_given_value_t) == 8);
static_assert(alignof(bridge_given_value_t) == 8);
static_assert(offsetof(bridge_given_value_t, text.at) == 0);
static_assert(offsetof(bridge_given_value_t, text.len) == 4);
static_assert(offsetof(bridge_given_value_t, list.at) == 0);
static_assert(offsetof(bridge_given_value_t, list.count) == 4);

typedef struct {
    uint32_t key;
    uint32_t key_len;
    enum bridge_given_kind kind;
    enum bridge_given_kind item;
    bridge_given_value_t v;
} bridge_given_t;
static_assert(sizeof(bridge_given_t) == 24);
static_assert(alignof(bridge_given_t) == 8);
static_assert(offsetof(bridge_given_t, key) == 0);
static_assert(offsetof(bridge_given_t, key_len) == 4);
static_assert(offsetof(bridge_given_t, kind) == 8);
static_assert(offsetof(bridge_given_t, item) == 12);
static_assert(offsetof(bridge_given_t, v) == 16);

constexpr uint32_t BRIDGE_CHANGE_HEAD = 24;
    #define BRIDGE_CHANGE_BYTES(n) \
        (BRIDGE_CHANGE_HEAD + (((uint32_t)(n) + 7u) & ~7u))

enum bridge_change_kind : uint32_t {
    BRIDGE_CHANGE_DESTROY = 1,
    BRIDGE_CHANGE_ATTACH = 2,
    BRIDGE_CHANGE_DETACH = 3,
    BRIDGE_CHANGE_CLONE = 4,
    BRIDGE_CHANGE_RESIZE = 5,
    BRIDGE_CHANGE_SEND = 6
};

typedef struct {
    uint64_t id;
    uint32_t slot;
    enum bridge_change_kind kind;
    uint32_t size;
    uint32_t pad;
} bridge_change_t;
static_assert(sizeof(bridge_change_t) == BRIDGE_CHANGE_HEAD);
static_assert(alignof(bridge_change_t) == 8);
static_assert(offsetof(bridge_change_t, id) == 0);
static_assert(offsetof(bridge_change_t, slot) == 8);
static_assert(offsetof(bridge_change_t, kind) == 12);
static_assert(offsetof(bridge_change_t, size) == 16);
static_assert(offsetof(bridge_change_t, pad) == 20);

typedef struct {
    uint32_t spans;
    uint32_t at;
} bridge_query_t;
static_assert(sizeof(bridge_query_t) == 8);
static_assert(alignof(bridge_query_t) == 4);
static_assert(offsetof(bridge_query_t, spans) == 0);
static_assert(offsetof(bridge_query_t, at) == 4);

typedef struct {
    uint32_t at;
    uint32_t len;
} bridge_text_t;

typedef uint64_t bridge_ref_keep_t;
typedef uint64_t bridge_ref_clear_t;
typedef uint64_t bridge_ref_cascade_t;
static_assert(sizeof(bridge_text_t) == 8);
static_assert(alignof(bridge_text_t) == 4);
static_assert(offsetof(bridge_text_t, at) == 0);
static_assert(offsetof(bridge_text_t, len) == 4);

typedef struct {
    uint32_t at;
    uint32_t count;
} bridge_items_t;
static_assert(sizeof(bridge_items_t) == 8);
static_assert(alignof(bridge_items_t) == 4);
static_assert(offsetof(bridge_items_t, at) == 0);
static_assert(offsetof(bridge_items_t, count) == 4);

typedef struct {
    uint32_t at;
    uint32_t room;
} bridge_list_cell_t;
static_assert(sizeof(bridge_list_cell_t) == 8);
static_assert(alignof(bridge_list_cell_t) == 4);
static_assert(offsetof(bridge_list_cell_t, at) == 0);
static_assert(offsetof(bridge_list_cell_t, room) == 4);

typedef struct {
    uint32_t field;
    uint32_t item;
    uint32_t room;
    uint32_t pad;
} bridge_list_field_t;
static_assert(sizeof(bridge_list_field_t) == 16);
static_assert(alignof(bridge_list_field_t) == 4);
static_assert(offsetof(bridge_list_field_t, field) == 0);
static_assert(offsetof(bridge_list_field_t, item) == 4);
static_assert(offsetof(bridge_list_field_t, room) == 8);
static_assert(offsetof(bridge_list_field_t, pad) == 12);

typedef struct {
    uint32_t count;
    uint32_t cells;
} bridge_list_record_t;
static_assert(sizeof(bridge_list_record_t) == 8);
static_assert(alignof(bridge_list_record_t) == 4);
static_assert(offsetof(bridge_list_record_t, count) == 0);
static_assert(offsetof(bridge_list_record_t, cells) == 4);

    #define BRIDGE_LIST(type, room) \
        struct { bridge_items_t head; type items[room]; }

typedef struct {
    uint32_t count;
    uint32_t at;
} bridge_list_t;
static_assert(sizeof(bridge_list_t) == 8);
static_assert(alignof(bridge_list_t) == 4);
static_assert(offsetof(bridge_list_t, count) == 0);
static_assert(offsetof(bridge_list_t, at) == 4);

constexpr uint32_t BRIDGE_OWNED_CAP = 8;

constexpr uint32_t BRIDGE_SPAN_SIZE = 4;

typedef struct {
    uint32_t table;
    uint32_t row;
    uint32_t generation;
} bridge_entity_t;
static_assert(sizeof(bridge_entity_t) == 12);
static_assert(alignof(bridge_entity_t) == 4);
static_assert(offsetof(bridge_entity_t, table) == 0);
static_assert(offsetof(bridge_entity_t, row) == 4);
static_assert(offsetof(bridge_entity_t, generation) == 8);

enum bridge_log : uint8_t {
    BRIDGE_LOG_ERR = 3,
    BRIDGE_LOG_WARN = 4,
    BRIDGE_LOG_NOTICE = 5,
    BRIDGE_LOG_INFO = 6,
    BRIDGE_LOG_DEBUG = 7
};

typedef struct {
    uint32_t barriers;
    uint32_t place;
    uint32_t system;
    uint8_t observer;
    uint8_t level;
    uint8_t pad[2];
    uint32_t text;
    uint32_t len;
    uint32_t arg[2];
} bridge_log_record_t;
static_assert(sizeof(bridge_log_record_t) == 32);
static_assert(alignof(bridge_log_record_t) == 4);
static_assert(offsetof(bridge_log_record_t, barriers) == 0);
static_assert(offsetof(bridge_log_record_t, place) == 4);
static_assert(offsetof(bridge_log_record_t, system) == 8);
static_assert(offsetof(bridge_log_record_t, observer) == 12);
static_assert(offsetof(bridge_log_record_t, level) == 13);
static_assert(offsetof(bridge_log_record_t, pad) == 14);
static_assert(offsetof(bridge_log_record_t, text) == 16);
static_assert(offsetof(bridge_log_record_t, len) == 20);
static_assert(offsetof(bridge_log_record_t, arg) == 24);

typedef struct {
    uint32_t (*declare)(uint32_t at);
    uint32_t (*add_system)(uint32_t at);
    uint32_t (*observe)(uint32_t at);
    uint64_t (*spawn)(void);
    void (*destroy)(uint64_t id);
    void (*attach)(uint64_t id, uint32_t slot, uint32_t ptr);
    void (*detach)(uint64_t id, uint32_t slot);
    uint32_t (*alloc)(uint32_t len);
    uint32_t (*describe)(uint32_t at);
    uint32_t (*find)(uint32_t at);
    uint32_t (*queued)(uint32_t out, uint32_t len);
    uint32_t (*holders)(uint32_t at);
    uint32_t (*clone)(uint32_t at);
    void (*resize)(uint32_t at);
    void (*send)(uint32_t slot, uint32_t ptr);
} bridge_entries_t;

    #ifdef __cplusplus
}
    #endif

#endif
