/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_ABI_H
    #define TEST_RULES_ABI_H

    #include "rules.h"

constexpr uint32_t ABI_STEPS = 16;
constexpr uint32_t ABI_WORDS = 16;
constexpr uint32_t ABI_BLOBS = 32;
constexpr uint32_t ABI_BYTES = 128;
constexpr uint32_t ABI_SCRATCH = 16384;
constexpr uint32_t ABI_SCRATCH_AT = 152;
static_assert(ABI_SCRATCH_AT == BRIDGE_HEADER_SPLIT);
constexpr uint32_t ABI_BLOB = 0x7FFF0000u;
constexpr uint32_t ABI_LAST_ID = 0x7FFE0000u;
constexpr uint32_t ABI_LAST_HIGH = 0x7FFD0000u;
constexpr uint32_t ABI_LAST_AT = 0x7FFC0000u;
constexpr uint32_t ABI_SETTINGS = ABI_STEPS + ABI_BLOBS;
constexpr int64_t ABI_RAW = -1;

enum abi_entry : uint32_t {
    ABI_DECLARE,
    ABI_ADD_SYSTEM,
    ABI_OBSERVE,
    ABI_ALLOC,
    ABI_ATTACH,
    ABI_SPAWN,
    ABI_CHECK,
    ABI_RAW_DECLARE,
    ABI_RAW_ADD_SYSTEM,
    ABI_RAW_OBSERVE,
    ABI_DESTROY,
    ABI_DETACH,
    ABI_SEND,
    ABI_QUEUED,
    ABI_CLONE,
    ABI_RESIZE,
    ABI_HOLDERS,
    ABI_DESCRIBE,
    ABI_FIND
};

enum abi_where : uint32_t {
    ABI_LOADS,
    ABI_AT_LOAD,
    ABI_IN_ACT
};

typedef struct {
    int64_t words[ABI_WORDS];
    uint32_t count;
} abi_step_t;

typedef struct {
    abi_step_t steps[ABI_STEPS];
    uint32_t step_count;
    uint8_t blobs[ABI_BLOBS][ABI_BYTES];
    uint32_t blob_len[ABI_BLOBS];
    uint32_t blob_count;
    uint32_t declared;
    uint32_t systems;
    int64_t persistent;
    int64_t spawns;
    int64_t changes;
    enum abi_where where;
    const char *ran;
    bool kept;
    bool writes;
    bool insists;
    char name[128];
    char why[256];
} abi_plan_t;

typedef struct {
    const char *name;
    uint32_t name_len;
    int64_t name_at;
    uint32_t kind;
    uint32_t size;
    uint32_t align;
    const char *desc;
    uint32_t on_unload;
    uint32_t storage;
    uint32_t on_destroy;
} abi_decl_t;

typedef struct {
    const char *name;
    uint32_t events;
    int64_t name_at;
    int64_t phase_at;
    int64_t terms_at;
    int64_t changes_at;
    bridge_term_t terms[4];
    uint32_t term_count;
    uint32_t changes[8];
    uint32_t change_count;
    bool observes;
} abi_sub_t;

typedef void (*abi_make_fn_t)(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);

typedef struct {
    const char *name;
    abi_make_fn_t make;
    uint32_t places;
} abi_fault_t;

typedef struct {
    host_t h;
    uint32_t loads;
    uint64_t at[8];
    uint32_t allocs;
    uint32_t warned;
    char heard[8192];
    uint32_t heard_len;
} abi_world_t;

extern const char ABI_POS_DESC[];
extern const char ABI_WIDE_DESC[];
extern const char ABI_MARK_DESC[];

uint32_t abi_faults(const abi_fault_t **faults);

uint32_t abi_blob(abi_plan_t *p, const void *bytes, uint32_t len);
void abi_step(abi_plan_t *p, const abi_step_t *s);
uint32_t abi_declare_plan(abi_plan_t *p, const abi_decl_t *d, uint32_t when);
void abi_subscribe_plan(abi_plan_t *p, const abi_sub_t *s, uint32_t when);
void abi_base(abi_plan_t *p, rules_rng_t *r);
void abi_go_on(abi_plan_t *p);

abi_decl_t abi_pos(const char *name);
abi_decl_t abi_tag(const char *name);
abi_decl_t abi_kinds(void);
abi_sub_t abi_sub(const char *name, uint32_t events, uint32_t slot);
int64_t abi_outside(rules_rng_t *r, uint32_t place, uint32_t len);
void abi_name(abi_plan_t *p, rules_rng_t *r, const char *ns,
    const char *code);

void abi_why(abi_plan_t *p, enum abi_where where, const char *format, ...);
uint32_t abi_thing(abi_plan_t *p);
const char *abi_subscriber(rules_rng_t *r, uint32_t *events);
const char *abi_free_name(abi_plan_t *p, rules_rng_t *r, uint32_t events);
void abi_spawn_one(abi_plan_t *p, uint32_t place);
abi_decl_t abi_either(abi_plan_t *p, rules_rng_t *r, const char *code);

void abi_make_other_layout(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_storage(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_ungranted(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_singleton_keep(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_tag_bytes(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_name_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_kind_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_name_zero(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_no_namespace(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_on_destroy_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_on_unload_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_declare_late(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_size_other(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_unread(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_declare_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_add_system_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_observe_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_term_write(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_change_ungranted(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_many_changes(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_name_twice(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_add_system_late(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_observe_late(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_events_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_subscriber_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_phase_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_access_neither(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_access_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_oper_unset(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_no_term(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_reserved_name(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_alloc_none(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_tag_value(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_attach_ungranted(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_value_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_alloc_exhausted(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_spawn_used_up(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_spawn_none(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);
void abi_make_storage_message(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad);

int abi_open(abi_world_t *x, bool bare);
void abi_close(abi_world_t *x);
void abi_forget(abi_world_t *x);
int abi_load(abi_world_t *x, const abi_plan_t *p, const char *identity);
bool abi_said(const abi_world_t *x, const char *pattern);

bool abi_say_fault(rules_try_t *t, const abi_world_t *x, const char *what);
bool abi_judge_run(abi_world_t *x, const abi_plan_t *p, rules_try_t *t,
    int before);
bool abi_try(abi_world_t *x, abi_plan_t *p, rules_try_t *t);

bool rules_abi_fault(rules_try_t *t);

#endif
