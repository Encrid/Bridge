/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_ABI_DECLARE_H
    #define BRIDGE_SRC_ABI_DECLARE_H

    #include "abi.h"

typedef struct {
    char text[160];
} abi_others_t;

typedef struct {
    module_t *m;
    bridge_declaration_t d;
    const char *desc;
    char *text;
    char name[NAME_MOST + 1];
    char *bare;
    uint64_t print;
    declared_type_t *c;
    declared_type_t *was;
    schema_t s;
    storage_refs_t refs;
    storage_lists_t lists;
} declaring_t;

typedef struct {
    uint32_t kinds;
    void (*found)(const schema_field_t *f, uint32_t at, void *ctx);
    void *ctx;
} field_walk_t;

typedef struct {
    storage_list_t *out;
    uint32_t n;
    bool nested;
} list_lister_t;

typedef struct {
    module_t *m;
    const declared_type_t *type;
    uint32_t rows;
    storage_run_t *runs;
    uint32_t run_count;
    uint32_t run_room;
    char lost[240];
    size_t lost_len;
    bool short_of;
    bool live;
    const uint8_t *bytes;
} relaying_t;

typedef struct {
    const schema_t *was;
    const schema_t *is;
    uint32_t from;
    uint32_t to;
    const char *path;
} relay_at_t;

constexpr uint32_t ABI_STORAGE_COUNT = BRIDGE_MESSAGE + 1;
extern const char *const ABI_STORAGE_NAMES[ABI_STORAGE_COUNT];

uint64_t abi_hash_text(const char *s, size_t n);

bool abi_is_same_layout(const declared_type_t *c, const declaring_t *g);

bool abi_is_listed(char **list, uint32_t count, const char *name);

bool abi_is_foreign(const module_t *m, const char *name);


bool abi_find_type(void *ctx, const char *bare, schema_named_t *named);

const module_t *abi_find_rival(const module_t *o, const module_t *m,
    const declared_type_t *c);

void abi_say_others(const module_t *m, const declared_type_t *c,
    abi_others_t *others);

bool abi_accepts(module_t *m, const declared_type_t *type, const char *name,
    uint32_t rows);


uint32_t abi_walk_fields(const schema_t *s, uint32_t base,
    const field_walk_t *v);

uint32_t abi_count_in(const schema_t *s, uint32_t kinds);

int abi_check_lists(declaring_t *g);
int abi_check_message(declaring_t *g);

void abi_add_run(relaying_t *l, uint32_t from, uint32_t to, uint32_t len);

void abi_say_lost(relaying_t *l, const char *name);

int abi_drop_field(relaying_t *l, const char *path, const schema_field_t *old);
int abi_check_relay_list(relaying_t *l, const char *path,
    const schema_field_t *old, const schema_field_t *new);
int abi_relay_list(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new);


const declared_type_t *abi_find_holder(const module_t *m,
    const declared_type_t *c, const module_t **by);

void abi_forget_runs(declared_type_t *c);

int abi_refuse_lost(module_t *m, const declared_type_t *was, uint32_t rows);

int abi_check_move(module_t *m, const declared_type_t *c,
    enum bridge_storage kept);

int abi_relay_fields(relaying_t *l, const relay_at_t *at);
int abi_relay_cells(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new);

int abi_relay(module_t *m, declared_type_t *was, enum bridge_kind kind,
    const schema_t *is);
int abi_check_integer(module_t *m, const char *what, const schema_t *was,
    const schema_t *is);

int abi_check_constants(module_t *m, const char *what,
    const declared_type_t *was, const schema_t *is);
int abi_check_held(relaying_t *l, const char *path,
    const declared_type_t *held, const declared_type_t *holds);

int abi_check_stated(declaring_t *g);

int abi_check_policy(declaring_t *g);

void abi_hold_declared(const declaring_t *g, uint32_t i);

int abi_check_on_destroy(const declaring_t *g);

int abi_check_same_on_destroy(const declaring_t *g);

int abi_check_on_clone(const declaring_t *g);

int abi_check_same_on_clone(const declaring_t *g);

int abi_read_layout(declaring_t *g);

int abi_check_refs(declaring_t *g);

int abi_check_size(declaring_t *g, uint32_t size, uint32_t align);

[[nodiscard]] int abi_check_found(const declaring_t *g);

void abi_take_found(const declaring_t *g, uint32_t i);

int abi_replace_type(declaring_t *g);

int abi_make_type(declaring_t *g);

int abi_say_unmade(declaring_t *g, declared_type_t *c);


#endif
