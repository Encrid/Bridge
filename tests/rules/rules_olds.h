/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_OLDS_H
    #define TEST_RULES_OLDS_H

    #include "rules_kept.h"

/*
** 1 reload of 1 module, or of 2 in a group, whose old instances queue changes:
** tests/rules/rules_kept_olds.c. The first 3 types are of the first module, and
** the others of the second one. A module can find types of the other one.
*/
constexpr uint32_t OLDS_EACH = 3;
constexpr uint32_t OLDS_TYPES = 2 * OLDS_EACH;
constexpr uint32_t OLDS_IDS = 4;
constexpr uint32_t OLDS_WALKS = 4;
constexpr uint32_t OLDS_PLAYS = 6;
constexpr uint32_t OLDS_CALLS = OLDS_PLAYS + OLDS_EACH + 1;
constexpr uint32_t OLDS_MOST = OLDS_IDS + 4 * OLDS_CALLS;
constexpr uint32_t OLDS_NONE = UINT32_MAX;

extern const char *const OLDS_NAMES[OLDS_TYPES];
extern const char OLDS_GO[];

constexpr uint32_t OLDS_HEARS = BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH
    | BRIDGE_ON_LEAVE;

enum olds_kind : uint32_t { OLDS_VALUE, OLDS_LIST, OLDS_TEXT, OLDS_MESSAGE,
    OLDS_KINDS };
enum olds_phase : uint32_t { OLDS_ENDS, OLDS_NEXT, OLDS_PHASES };

/*
** What a draw does in each of its worlds: the shutdown makes the calls, with or
** without the new instance beside it, or the last phases before the reload do, or
** nothing does.
*/
enum olds_world : uint32_t { OLDS_BESIDE, OLDS_ALONE, OLDS_PHASED, OLDS_SILENT,
    OLDS_WORLDS };

/*
** A type of a version. It has a field more, or not its field b. The config can
** accept the loss of the rows that are off, and of b. The owner is OLDS_NONE for
** a type that no module declares.
*/
typedef struct {
    enum olds_kind kind;
    enum bridge_storage storage;
    uint32_t owner;
    bool more;
    bool less;
    bool deletes;
    bool accepts[2];
    bool knows[2];
} olds_type_t;

/*
** A call of tests/modules/played.h, with the type and not its place. The type
** OLDS_NONE is pa:Go, which a module outside of the reload hears.
*/
typedef struct {
    uint32_t op;
    uint32_t turn;
    uint32_t type;
    uint32_t seed;
} olds_call_t;

typedef struct {
    plan_world_t w;
    enum olds_world way;
    bool fails;
    uint32_t modules;
    uint32_t types;
    olds_type_t was[OLDS_TYPES];
    olds_type_t to[OLDS_TYPES];
    uint32_t place[2][OLDS_TYPES];
    uint32_t start[OLDS_IDS][OLDS_TYPES];
    bool off[OLDS_IDS][OLDS_TYPES];
    bool goes[OLDS_IDS];
    olds_call_t calls[OLDS_PHASES][2][OLDS_CALLS];
    uint32_t call_count[OLDS_PHASES][2];
    uint32_t born[OLDS_PHASES][2];
} olds_t;

void olds_draw(olds_t *x, rules_rng_t *r);
bool olds_is_changed(const olds_type_t *a, const olds_type_t *b);
void olds_state_types(olds_t *x, plan_t *p, uint32_t i, const olds_type_t *t);
void olds_state_ids(const uint64_t *id, plan_t *p);
void olds_state_calls(const olds_t *x, plan_t *p, enum olds_phase phase,
    uint32_t i);
void olds_tell(const olds_t *x, rules_try_t *t);

/*
** What a world has in the end. The entities are in the order in which the modules
** made them, so 2 worlds that give them other ids can be equal. The sum of a list
** is of its items.
*/
typedef struct {
    int is;
    uint64_t sum;
    uint64_t items;
} olds_value_t;

typedef struct {
    olds_value_t v[OLDS_MOST][OLDS_TYPES + 1];
    uint32_t storage[OLDS_TYPES];
    uint32_t size[OLDS_TYPES];
    int64_t entities;
} olds_seen_t;

void olds_look(const olds_t *x, const olds_type_t *t, const uint64_t *id,
    uint32_t count, olds_seen_t *out);
bool olds_compare(const olds_seen_t *a, const olds_seen_t *b,
    rules_try_t *why);

bool olds_try_waits(rules_rng_t *r, uint32_t *ways, rules_try_t *t);
bool olds_try_share(rules_rng_t *r, uint32_t *ways, rules_try_t *t);

#endif
