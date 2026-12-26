/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_RELAY_H
    #define TEST_RULES_RELAY_H

    #include "rules_plan.h"

/*
** The relay rule makes a world of the types pl:E (an enum), pl:N (a struct),
** pl:C (a struct with fields of each kind, of pl:N, of pl:E, an array, and
** fr, which was gr), pl:T (a tag) and pl:L (a struct with a list that it
** keeps, of numbers, of pl:N or of pl:E). Each trial changes 1 thing of an old
** layout of them, and relays a value of the old layout with bridge_relay.
*/
constexpr uint32_t RELAY_FIELDS = 8;
constexpr uint32_t RELAY_CONSTANTS = 6;
constexpr uint32_t RELAY_KINDS = 20;
constexpr uint32_t RELAY_ROOM = 512;
constexpr uint32_t RELAY_TEXT = 256;

enum relay_what : uint8_t {
    RELAY_PRIM,
    RELAY_NESTED,
    RELAY_ENUM
};

typedef struct {
    char name[8];
    uint8_t prim;
    uint8_t count;
    enum relay_what what;
} relay_field_t;

/* The field fr had the name gr, and it is 1 of so many old names, or none. */
typedef struct {
    relay_field_t f[RELAY_FIELDS];
    uint32_t n;
    uint32_t renames;
} relay_struct_t;

/* An enum, or a bitmask with bits, which has an unsigned integer. */
typedef struct {
    uint8_t base;
    bool bits;
    char names[RELAY_CONSTANTS][4];
    int32_t values[RELAY_CONSTANTS];
    uint32_t n;
} relay_enum_t;

typedef struct {
    relay_enum_t e;
    relay_struct_t n;
    relay_struct_t c;
    relay_field_t l;
} relay_types_t;

typedef struct {
    uint32_t size;
    uint32_t align;
    uint32_t at[RELAY_FIELDS];
} relay_laid_t;

typedef struct {
    relay_types_t now;
    relay_types_t old;
    uint32_t kind;
    bool tag;
    bool on_enum;
    bool on_list;
    bool undescribed;
    bridge_items_t head;
    uint32_t size;
    char refusal[RELAY_TEXT];
    char lost[RELAY_TEXT];
    uint32_t lost_room;
    uint8_t in[RELAY_ROOM];
    uint8_t out[RELAY_ROOM];
    uint8_t want[RELAY_ROOM];
} relay_trial_t;

/* The old descriptions of a trial, as a save keeps them. */
typedef struct {
    alignas(8) uint8_t room[4][1024];
    bridge_buffer_t was[4];
    uint32_t count;
    uint32_t len;
    uint32_t size;
    uint32_t align;
} relay_olds_t;

typedef struct {
    const char *name;
    uint8_t size;
} relay_prim_t;

typedef void (*relay_spoil_fn_t)(relay_trial_t *x, rules_rng_t *r);

extern const relay_prim_t RELAY_PRIMS[10];
extern const char *const RELAY_KIND_NAMES[RELAY_KINDS];

void relay_make(relay_types_t *t, rules_rng_t *r);
void relay_make_list(relay_field_t *f, rules_rng_t *r);
void relay_shuffle(relay_field_t *f, uint32_t n, rules_rng_t *r);

void relay_get_laid(const relay_types_t *t, const relay_field_t *f,
    uint32_t *size, uint32_t *align);
void relay_lay(const relay_types_t *t, const relay_struct_t *s,
    relay_laid_t *l);
void relay_write_struct(const relay_struct_t *s, char *out, size_t room);
void relay_lay_list(const relay_types_t *t, relay_laid_t *l);
void relay_write_list(const relay_field_t *f, char *out, size_t room);
void relay_write_enum(const relay_enum_t *e, char *out, size_t room);

int relay_find(const relay_struct_t *s, const char *name);
uint32_t relay_pick(const relay_struct_t *s, rules_rng_t *r, uint32_t want);
void relay_spoil(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_gain(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_value(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_remove(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_widen(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_tag(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_add(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_nested(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_grow(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_order(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_type(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_drop(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_rename(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_shorten(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_was(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_sign(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_list(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_undescribed(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_enum_field(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_nested_type(relay_trial_t *x, rules_rng_t *r);
void relay_spoil_list_room(relay_trial_t *x, rules_rng_t *r);

void relay_add_lost(relay_trial_t *x, const char *path);
void relay_check_enum(relay_trial_t *x, const char *what);
void relay_carry_list(relay_trial_t *x);
void relay_carry_field(relay_trial_t *x, uint32_t i, const relay_laid_t *was,
    const relay_laid_t *is);
void relay_expect(relay_trial_t *x);
void relay_plan(const relay_types_t *t, plan_t *p);
void relay_describe_olds(const relay_trial_t *x, relay_olds_t *o);
bool relay_call(plan_world_t *w, relay_trial_t *x, bridge_relay_t *q,
    rules_try_t *t);
bool relay_try(plan_world_t *w, relay_trial_t *x, rules_try_t *t);
bool relay_try_frozen(bool turned, rules_try_t *t);
bool relay_try_large(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    rules_rng_t *r);
bool relay_try_bent(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    rules_rng_t *r);

bool rules_relay(rules_try_t *t);

#endif
