/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t ROOM_TYPES = 3;
constexpr uint32_t ROOM_IDS = 48;
constexpr uint32_t ROOM_WORLDS = 16;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[ROOM_TYPES] = { "pa:Row", "pa:Near",
    "pa:Far" };

typedef struct {
    plan_world_t w;
    uint32_t words[ROOM_TYPES];
    uint32_t wants[ROOM_IDS];
    uint32_t types[ROOM_TYPES];
    uint64_t ids[ROOM_IDS];
} room_world_t;

static uint32_t left;
static uint32_t placed;

/* A world of 1 table type and 2 sparse sets, with that much of columns. */
static bool open_with(room_world_t *s, uint64_t columns)
{
    plan_t p = {};
    plan_module_t m = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };

    s->w = (plan_world_t){ .columns = columns, .sets = 2 };
    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        plan_add(&p, "t 1 %u %u 4 %s { uint32_t v[%u]; }", k ? 2 : 1,
            4 * s->words[k], NAMES[k], s->words[k]);
    if (!plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !bridge_spawn(s->w.h.w, ME, s->ids, ROOM_IDS))
        return (true);
    plan_close(&s->w);
    return (false);
}

/* The least columns with which the world opens, near enough. */
static uint64_t find_least(room_world_t *s)
{
    uint64_t low = 0;
    uint64_t high = 1 << 20;
    uint64_t mid;

    while (high - low > 64) {
        mid = low + (high - low) / 2u;
        if (open_with(s, mid)) {
            plan_close(&s->w);
            high = mid;
        } else {
            low = mid;
        }
    }
    return (high);
}

/* Attaches to entity i each type that it wants, in the edits from e. */
static uint32_t ask(const room_world_t *s, uint32_t i, bridge_edit_t *e)
{
    static const uint32_t zero[16];
    uint32_t n = 0;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        if (s->wants[i] >> k & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
                s->ids[i], zero };
    return (n);
}

static uint32_t read_carried(const room_world_t *s, uint32_t i)
{
    uint32_t has = 0;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        if (bridge_read_value(s->w.h.w, s->ids[i], s->types[k],
            (bridge_buffer_t){}) % 3 != 0)
            has |= 1u << k;
    return (has);
}

/* Entity i has all that it wants, or nothing and no room for it alone. */
static bool check_one(room_world_t *s, uint32_t i, rules_try_t *t)
{
    bridge_edit_t e[ROOM_TYPES];
    uint32_t has = read_carried(s, i);

    if (has == s->wants[i]) {
        placed++;
        return (true);
    }
    left++;
    if (has)
        snprintf(t->why, sizeof(t->why), "entity %u wants the types %x and "
            "has %x of them", i, s->wants[i], has);
    (void)bridge_write(s->w.h.w, ME, e, ask(s, i, e));
    if (!has && read_carried(s, i))
        snprintf(t->why, sizeof(t->why), "the write left entity %u, which "
            "wants the types %x, for want of room, and it fits right after",
            i, s->wants[i]);
    return (!t->why[0]);
}

static bool run_trial(room_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    static bridge_edit_t e[ROOM_IDS * ROOM_TYPES];
    uint32_t n = 0;
    bool ok = true;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        s->types[k] = plan_find_type(s->w.h.w, NAMES[k]);
    for (uint32_t i = 0; i < ROOM_IDS; i++) {
        s->wants[i] = i < ROOM_TYPES ? 1u << i : 1 + rules_below(r, 7);
        n += ask(s, i, e + n);
    }
    (void)bridge_write(s->w.h.w, ME, e, n);
    for (uint32_t i = 0; ok && i < ROOM_IDS; i++)
        ok = check_one(s, i, t);
    if (ok && bridge_spawn(s->w.h.w, ME, s->ids, 1)) {
        snprintf(t->why, sizeof(t->why), "the module does not run: %s",
            plan_heard.error);
        ok = false;
    }
    return (ok);
}

/*
** A barrier that has no room for all the rows of an entity leaves the entity
** as it was, and takes no room for it: docs/extern/bridge.h.md, *The tables
** of storage*. So no entity that a write left for want of room fits when the
** same edits of it come alone right after. The first 3 entities give each
** table of the write a row, so no empty table gives its room back.
*/
bool rules_room(rules_try_t *t)
{
    static room_world_t s;
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    uint64_t least;
    uint32_t bytes;
    bool ok = true;

    for (uint32_t i = 0; ok && i < ROOM_WORLDS; i++) {
        bytes = 0;
        for (uint32_t k = 0; k < ROOM_TYPES; k++) {
            s.words[k] = 1 + rules_below(&r, 16);
            bytes += 4 * s.words[k] + 8;
        }
        least = i ? least : find_least(&s);
        if (!open_with(&s, least + rules_below(&r, bytes * ROOM_IDS / 2)))
            continue;
        ok = run_trial(&s, &r, t);
        plan_close(&s.w);
    }
    rules_need("an entity that is placed", placed);
    rules_need("an entity that is left for want of room", left);
    return (ok);
}
