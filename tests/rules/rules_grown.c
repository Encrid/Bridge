/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** The host adds 1 row at a time to a table. When the table grows, it asks for
** its room times table_growth, divided by 100: docs/extern/bridge.h.md, *The
** tables of storage*. So the columns in use stay the same in most barriers,
** and each time that they grow, they grow by that part or more. At 100, they
** grow by the row that comes, and no more. They do that too if the part is
** more than 32 bits hold.
*/
constexpr uint32_t GROWN_ROWS = 400;
constexpr uint32_t GROWN_FIRST = 64;
constexpr uint32_t GROWN_SIZE = 64;
constexpr uint32_t GROWN_ROW = GROWN_SIZE + 8;
constexpr uint32_t GROWN_ROUND = 256;
constexpr uint32_t GROWN_HUGE = UINT32_MAX - 1000;

static const char ME[] = "pa:one@0.1.0";

static void set_growth(host_t *h, void *ud)
{
    h->cfg.table_growth = *(const uint32_t *)ud;
}

static uint64_t count_used(plan_world_t *w)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    return (bridge_usage(w->h.w, &used, &most) ? 0 : used.columns);
}

/* The columns in use before a row and after it, in a table of rows rows. */
static bool judge(uint64_t was, uint64_t now, uint32_t growth, uint32_t rows)
{
    const uint64_t more = now - was;

    if (now < was || now < (uint64_t)rows * GROWN_ROW)
        return (false);
    if (rows < GROWN_FIRST || !more)
        return (true);
    if (growth == 100 || growth >= GROWN_HUGE)
        return (more <= GROWN_ROW + GROWN_ROUND);
    return (more + GROWN_ROUND >= (uint64_t)(rows - 1) * GROWN_ROW
        * (growth - 100) / 100);
}

static bool add_rows(plan_world_t *w, uint32_t growth, rules_try_t *t)
{
    static const uint8_t value[GROWN_SIZE];
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = value,
        .type = plan_find_type(w->h.w, "pa:Row") };
    uint64_t was = 0;
    uint64_t now;

    for (uint32_t i = 1; i <= GROWN_ROWS; i++) {
        if (bridge_spawn(w->h.w, ME, &e.id, 1)
            || bridge_write(w->h.w, ME, &e, 1))
            return (kept_fail(t, "no row: %s", plan_heard.error));
        now = count_used(w);
        if (!judge(was, now, growth, i))
            return (kept_fail(t, "table_growth %u, row %u: %llu bytes of "
                "columns, and then %llu", growth, i, (unsigned long long)was,
                (unsigned long long)now));
        was = now;
    }
    return (true);
}

bool rules_grown(rules_try_t *t)
{
    const plan_module_t me = { .identity = ME, .file = "planned" };
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 81 };
    uint32_t growth = t->seed % 4 == 0 ? 100 : t->seed % 4 == 1
        ? GROWN_HUGE + rules_below(&r, 1001) : 110 + rules_below(&r, 190);
    plan_world_t w = { .gap = BRIDGE_NONE, .set = set_growth, .ud = &growth };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t %u %u %u 4 pa:Row { uint32_t v[%u]; }", BRIDGE_STRUCT,
        BRIDGE_TABLE, GROWN_SIZE, GROWN_SIZE / 4u);
    ok = (!plan_open(&w) && !plan_load(&w, &p, &me)) || kept_fail(t,
        "no world: %s", plan_heard.error);
    ok = ok && add_rows(&w, growth, t);
    plan_close(&w);
    return (ok);
}
