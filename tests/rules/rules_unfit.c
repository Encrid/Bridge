/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A singleton and a direct-indexed type take their bytes at declare, and so do
** the cells of the lists of a type. A world with exactly these bytes takes the
** type. They are the bytes of the values and of the cells, and at most 16 more
** for each of their blocks. With 16 less, the module does not load, and the
** record names the type, the bytes that it asks for and the columns:
** docs/extern/bridge_abi.h.md, *Messages*. No columns have room for a type of
** 2^31 bytes or more. A value of a host goes through the scratch arena of the
** module, and fits when it takes all of it: docs/extern/bridge.h.md, *scratch*.
** In the world with exactly these bytes, each id of the budget is in use and
** has a direct-indexed value, all from 1 call, which writes a singleton too. So
** each walk over the entities or over the changes ends at the last place of its
** array, and the test build has no byte after it. A write to the first id after
** them is refused.
*/
constexpr uint32_t UNFIT_WIDE = 1 << 20;
constexpr uint32_t UNFIT_LESS = 16;
constexpr uint32_t UNFIT_STEP = 16;
constexpr uint32_t UNFIT_KINDS = 3;
constexpr uint32_t UNFIT_LISTS = 3;
constexpr uint32_t UNFIT_IDS = 64;
constexpr uint32_t UNFIT_MOST = UNFIT_IDS * 9;
static_assert(UNFIT_IDS % KEPT_STEP == 0);
constexpr uint32_t UNFIT_WORDS = 64;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    enum bridge_storage storage;
    uint32_t lists;
    uint32_t numbers;
    uint32_t entities;
    uint32_t size;
    uint32_t policy;
    bool fills;
    bool full;
} unfit_t;

static void set_entities(host_t *h, void *ud)
{
    const unfit_t *u = ud;

    h->cfg.budget.entities = u->entities;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.budget.references = 1;
}

/*
** The edits that give a value to each id but 0, and the name of the last of
** them to the singleton.
*/
static uint32_t state_edits(const unfit_t *u, bridge_world_t *w,
    const uint64_t *ids, bridge_edit_t *e)
{
    static uint32_t value[UNFIT_MOST][UNFIT_WORDS];
    const uint32_t row = plan_find_type(w, "pa:Row");

    for (uint32_t i = 0; i < u->entities; i++) {
        value[i][0] = i + 1;
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, row, ids[i], value[i] };
    }
    e[u->entities - 1].value = &ids[u->entities - 2];
    e[u->entities - 1].id = 0;
    e[u->entities - 1].type = plan_find_type(w, "pa:One");
    return (row);
}

/* Each id but 0 is an entity with a value that no other has. */
static bool fill(const unfit_t *u, bridge_world_t *w)
{
    static uint64_t ids[UNFIT_MOST];
    static bridge_edit_t e[UNFIT_MOST];
    uint32_t got[UNFIT_WORDS] = {};
    bool ok = !bridge_spawn(w, ME, ids, u->entities - 1);
    const uint32_t row = state_edits(u, w, ids, e);

    ok = ok && !bridge_write(w, ME, e, u->entities) && rules_takes_own(w);
    e[0].id = (1ull << 32) + u->entities;
    ok = ok && bridge_write(w, ME, e, 1) != 0;
    for (uint32_t i = 0; ok && i < u->entities - 1; i++)
        ok = bridge_read_value(w, ids[i], row, (bridge_buffer_t){ got,
            sizeof(got) }) == 1 && got[0] == i + 1;
    return (ok);
}

/*
** Loads the type in a world of these columns, and gives the bytes in use. Only a
** direct-indexed type has another one before it, so each other type can be the
** only one that takes columns, up to the last byte.
*/
static int try_columns(unfit_t *u, uint64_t columns, uint64_t *used)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .spawns = u->entities - 1 };
    plan_world_t w = { .gap = BRIDGE_NONE, .columns = columns,
        .set = set_entities, .ud = u };
    bridge_budget_t now = {};
    plan_t p = {};
    int rc;

    plan_add(&p, "p %u", u->policy);
    if (u->storage == BRIDGE_DIRECT_INDEXED)
        plan_add(&p, "t 1 %u 8 8 pa:One { bridge_ref_clear_t a; }",
            (uint32_t)BRIDGE_SINGLETON);
    plan_add(&p, "t %u %u %u 4 pa:Row { uint32_t v[%u]; %s }", BRIDGE_STRUCT,
        u->storage, u->size, u->numbers, u->lists ? u->lists == 1
        ? "bridge_text_t a;" : u->lists == 2 ? "bridge_text_t a; "
        "bridge_text_t b;" : "bridge_text_t a[3];" : "");
    if (plan_open(&w))
        return (-1);
    rc = plan_load(&w, &p, &me);
    (void)bridge_usage(w.h.w, &now, nullptr);
    *used = now.columns;
    if (!rc && u->fills && u->storage == BRIDGE_DIRECT_INDEXED)
        u->full = fill(u, w.h.w);
    plan_close(&w);
    return (rc);
}

/* The bytes of the values, and a cell of 8 bytes for each list of each. */
static uint64_t count_bytes(const unfit_t *u)
{
    const uint64_t holders = u->storage == BRIDGE_SINGLETON ? 1 : u->entities;

    return (holders * (8ull * u->lists + (u->storage == BRIDGE_TABLE ? 0
        : u->size)));
}

/*
** What a type takes past its values, at most. Each block is rounded up to 16
** bytes: 1 of the other type and 1 before the cells of a direct-indexed type,
** those that say where the cells of the lists are, and the end of a singleton.
*/
static uint64_t count_more(const unfit_t *u)
{
    uint64_t more = u->storage == BRIDGE_DIRECT_INDEXED ? 2 * UNFIT_STEP : 0;

    if (u->lists)
        more += UNFIT_STEP * (u->lists + 1ull);
    if (u->storage == BRIDGE_SINGLETON)
        more += (UNFIT_STEP - u->size % UNFIT_STEP) % UNFIT_STEP;
    return (more);
}

static void expect(const unfit_t *u, uint32_t columns, char *text, size_t room)
{
    const char *also = u->lists ? ", and the cells of its lists" : "";

    if (u->storage == BRIDGE_SINGLETON)
        snprintf(text, room, "type 'pa:Row' is a singleton, and [budget] "
            "columns of %u bytes has no room for its %u bytes%s", columns,
            u->size, also);
    else if (u->storage == BRIDGE_TABLE)
        snprintf(text, room, "type 'pa:Row' holds %u lists or strings, and "
            "[budget] columns of %u bytes has no room for their cells",
            u->lists, columns);
    else
        snprintf(text, room, "type 'pa:Row' is direct-indexed, and [budget] "
            "columns of %u bytes has no room for a cell of %u bytes for each "
            "of %u entities%s", columns, u->size, u->entities, also);
}

static bool try_huge(unfit_t u, rules_rng_t *r, rules_try_t *t)
{
    char text[256];
    uint64_t used;

    u.numbers = (1u << 29) + rules_below(r, 1 << 20);
    u.size = 4 * u.numbers + 8 * u.lists;
    expect(&u, UNFIT_WIDE, text, sizeof(text));
    return ((try_columns(&u, UNFIT_WIDE, &used) > 0 && plan_said(text))
        || kept_fail(t, "%u bytes do not give '%s', but '%s'", u.size, text,
        plan_heard.error));
}

static void set_scratch(bridge_module_config_t *cfg, void *ud)
{
    cfg->scratch = *(const uint32_t *)ud;
}

/* A value of the whole scratch arena fits, and one of 4 bytes more does not. */
static bool try_scratch(rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t VALUE[2049];
    uint32_t scratch = 4 * (1024 + rules_below(r, 1024));
    const plan_module_t me = { .identity = ME, .file = "planned",
        .state = set_scratch, .ud = &scratch };
    plan_world_t w = {};
    plan_t p = {};
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = VALUE };
    int got[2] = { -1, -1 };

    for (uint32_t i = 0; i < 2; i++)
        plan_add(&p, "t 1 1 %u 4 pa:T%u { uint32_t v[%u]; }", scratch + 4 * i,
            i, scratch / 4 + i);
    if (plan_open(&w) || plan_load(&w, &p, &me)
        || bridge_spawn(w.h.w, ME, &e.id, 1))
        (void)kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; !t->why[0] && i < 2; i++) {
        e.type = plan_find_type(w.h.w, i ? "pa:T1" : "pa:T0");
        got[i] = bridge_write(w.h.w, ME, &e, 1);
    }
    plan_close(&w);
    return (!t->why[0] && ((!got[0] && got[1] == 1) || kept_fail(t, "in a "
        "scratch arena of %u bytes, a value of these bytes gives %d, and one "
        "of 4 more %d", scratch, got[0], got[1])));
}

bool rules_unfit(rules_try_t *t)
{
    static const enum bridge_storage KINDS[UNFIT_KINDS] = { BRIDGE_SINGLETON,
        BRIDGE_DIRECT_INDEXED, BRIDGE_TABLE };
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 83 };
    rules_rng_t more = { t->seed ^ 0x6a09e667f3bcc909ull };
    unfit_t u = { .storage = KINDS[t->seed % UNFIT_KINDS] };
    char text[256];
    uint64_t need;
    uint64_t used;

    if (!try_scratch(&r, t) || !rules_kept_topped(&r, t)
        || !rules_kept_edges(&more, t) || !rules_kept_wide(&more, t))
        return (false);
    u.lists = u.storage == BRIDGE_TABLE ? 1 + rules_below(&r, UNFIT_LISTS)
        : (uint32_t)(t->seed / UNFIT_KINDS % (UNFIT_LISTS + 1));
    u.numbers = 8 + rules_below(&r, 40);
    u.entities = UNFIT_IDS * (2 + rules_below(&r, 8));
    u.policy = 1 + rules_below(&r, 3);
    u.size = 4 * u.numbers + 8 * u.lists;
    if (try_columns(&u, UNFIT_WIDE, &need) || !need)
        return (kept_fail(t, "no load with room: %s", plan_heard.error));
    if (need < count_bytes(&u) || need > count_bytes(&u) + count_more(&u))
        return (kept_fail(t, "a type takes %llu bytes, and its values have "
            "%llu", (unsigned long long)need,
            (unsigned long long)count_bytes(&u)));
    u.fills = true;
    if (try_columns(&u, need, &used) || used != need)
        return (kept_fail(t, "no load with the %llu bytes that it needs: %s",
            (unsigned long long)need, plan_heard.error));
    if (u.full != (u.storage == BRIDGE_DIRECT_INDEXED))
        return (kept_fail(t, "%u entities do not keep a value each: %s",
            u.entities - 1, plan_heard.error));
    u.fills = false;
    expect(&u, (uint32_t)need - UNFIT_LESS, text, sizeof(text));
    if (try_columns(&u, need - UNFIT_LESS, &used) <= 0 || !plan_said(text))
        return (kept_fail(t, "%llu bytes do not give '%s', but '%s'",
            (unsigned long long)need - UNFIT_LESS, text, plan_heard.error));
    return (u.storage == BRIDGE_TABLE || try_huge(u, &r, t));
}
