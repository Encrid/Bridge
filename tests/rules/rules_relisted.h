/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_RELISTED_H
    #define TEST_RULES_RELISTED_H

    #include "rules_kept.h"

/*
** A module declares pa:E, an enum, and 4 structs. A field of a struct is 1 value,
** an array, a list or an array of strings. Its values are words, pa:E or structs
** of before it, so a list can lie at any depth. A reload changes some of them: a
** field more or fewer, another order, length, room, item or storage layout, or a
** constant more. In each second seed, a reload goes back to the version before.
**
** The model has each version as a list of leaves. A leaf is a word or a list at
** its path, and its value comes from the seed of its row and from the path. A
** reload is refused if a list goes or changes, or if a word goes that the config
** does not state: docs/extern/bridge_abi.h.md, *Lists*. Then the versions stay
** as they were. Else each leaf keeps its value, and a new one is 0 or empty.
*/
constexpr uint32_t BAG_TYPES = 4;
constexpr uint32_t BAG_FIELDS = 4;
constexpr uint32_t BAG_STEPS = 6;
constexpr uint32_t BAG_LEAVES = 128;
constexpr uint32_t BAG_SIZE = 640;
constexpr uint32_t BAG_ITEM = 96;
constexpr uint32_t BAG_IDS = 3;
constexpr uint32_t BAG_LOSSES = 24;

/* What a field is made of: a struct by its number, or 1 of these. */
constexpr uint32_t BAG_WORD = BAG_TYPES;
constexpr uint32_t BAG_COLUMNS = 1u << 22;
constexpr uint32_t BAG_WIDE = BAG_TYPES + 1;
constexpr uint32_t BAG_ENUM = BAG_TYPES + 2;
constexpr uint32_t BAG_ALL = BAG_TYPES + 3;

enum bag_form : uint32_t { B_ONE, B_ARRAY, B_LIST, B_TEXTS };

/* Why a reload is refused. More than 1 can be true. */
enum bag_why : uint32_t { B_LOST = 1, B_OTHER = 2, B_DEEP = 4, B_LOSES = 8 };

/* The count is the length of an array, or the room of a list. */
typedef struct {
    enum bag_form form;
    uint32_t of;
    uint32_t count;
    uint32_t name;
} bag_field_t;

typedef struct {
    bag_field_t f[BAG_FIELDS];
    uint32_t count;
} bag_type_t;

/* The enum is the last one of the storage layouts. */
typedef struct {
    bag_type_t t[BAG_TYPES];
    enum bridge_storage storage[BAG_TYPES + 1];
    uint32_t constants;
} bag_version_t;

typedef struct {
    uint32_t path;
    uint32_t at;
    enum bag_form form;
    uint32_t of;
    uint32_t count;
} bag_leaf_t;

typedef struct {
    bag_leaf_t l[BAG_LEAVES];
    uint32_t count;
} bag_leaves_t;

/* The versions of a world, and the rows of each type since a version. */
typedef struct {
    plan_world_t w;
    bag_version_t v[BAG_STEPS + 1];
    bool arrayed;
    uint32_t now;
    uint32_t names;
    bool lone[BAG_TYPES];
    bool keeps[BAG_TYPES];
    bool pairs;
    bool full;
    uint64_t columns;
    uint64_t ids[BAG_IDS];
    bool has[BAG_TYPES][BAG_IDS];
    bool off[BAG_TYPES][BAG_IDS];
    uint32_t since[BAG_TYPES][BAG_IDS];
    uint32_t seeds[BAG_TYPES][BAG_IDS];
    char losses[BAG_LOSSES][40];
    uint32_t loss_count;
    uint32_t why;
    char lacks[96];
} bags_t;

extern const char *const BAG_NAMES[BAG_TYPES];

uint32_t bag_mix(uint32_t seed, uint32_t k);
uint32_t bag_measure(const bag_version_t *v, uint32_t of, uint32_t *align);
void bag_walk(const bag_version_t *v, uint32_t of, bag_leaves_t *out);
const bag_leaf_t *bag_find(const bag_leaves_t *is, const bag_leaf_t *leaf);
void bag_start(bags_t *x, rules_rng_t *r);
void bag_change(bags_t *x, bool back, bool taken, rules_rng_t *r);
bool bag_is_relaid(const bag_version_t *a, const bag_version_t *b, uint32_t of);

#endif
