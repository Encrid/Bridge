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
** more than 32 bits hold, in rows or in bytes. A table with room for a row does
** not grow, and a new value of a row that is there takes no room.
*/
constexpr uint32_t GROWN_ROWS = 400;
constexpr uint32_t GROWN_FIRST = 64;
constexpr uint32_t GROWN_SIZE = 120;
constexpr uint32_t GROWN_ROW = GROWN_SIZE + 8;
constexpr uint32_t GROWN_ROUND = 256;
constexpr uint32_t GROWN_AGAIN = 32;
constexpr uint32_t GROWN_HUGE = UINT32_MAX - 1000;

/*
** From a room of 1 row, this growth asks for 8 rows more than 4 GiB hold. So
** the low 32 bits of its bytes are a block that has room for 8 rows.
*/
constexpr uint32_t GROWN_WRAPS = 100 * ((1u << 25) + 8);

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
    if (growth == 100 || growth >= GROWN_WRAPS)
        return (more <= GROWN_ROW + GROWN_ROUND);
    return (more + GROWN_ROUND >= (uint64_t)(rows - 1) * GROWN_ROW
        * (growth - 100) / 100);
}

/* The room of the table after row i, in rows. */
static uint32_t grow(uint32_t room, uint32_t growth, uint32_t i)
{
    const uint64_t longer = (uint64_t)room * growth / 100;

    if (i <= room)
        return (room);
    return (longer > i && growth < GROWN_WRAPS ? (uint32_t)longer : i);
}

/* The new row, and new values for the rows before it, in 1 barrier. */
static bool write_last(plan_world_t *w, const uint64_t *ids, uint32_t rows,
    uint32_t type)
{
    static const uint8_t value[GROWN_SIZE];
    const uint32_t count = rows < GROWN_AGAIN ? rows : GROWN_AGAIN;
    bridge_edit_t e[GROWN_AGAIN];

    for (uint32_t i = 0; i < count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, ids[rows - 1 - i],
            value };
    return (!bridge_write(w->h.w, ME, e, count));
}

static bool add_rows(plan_world_t *w, uint32_t growth, rules_try_t *t)
{
    static uint64_t ids[GROWN_ROWS];
    const uint32_t type = plan_find_type(w->h.w, "pa:Row");
    uint32_t room = 0;
    uint32_t before;
    uint64_t was = 0;
    uint64_t now;

    for (uint32_t i = 1; i <= GROWN_ROWS; i++) {
        if (bridge_spawn(w->h.w, ME, &ids[i - 1], 1)
            || !write_last(w, ids, i, type))
            return (kept_fail(t, "no row: %s", plan_heard.error));
        now = count_used(w);
        if (!judge(was, now, growth, i))
            return (kept_fail(t, "table_growth %u, row %u: %llu bytes of "
                "columns, and then %llu", growth, i, (unsigned long long)was,
                (unsigned long long)now));
        before = room;
        room = grow(room, growth, i);
        if ((now != was) != (room != before))
            return (kept_fail(t, "table_growth %u, row %u: %llu bytes of "
                "columns after %llu, and room for %u rows after %u", growth, i,
                (unsigned long long)now, (unsigned long long)was, room,
                before));
        was = now;
    }
    return (true);
}

static bool try_growth(uint32_t growth, rules_try_t *t)
{
    const plan_module_t me = { .identity = ME, .file = "planned" };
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

bool rules_grown(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 81 };
    const uint32_t turn = rules_turn(t->seed) % 4;

    if (turn == 2)
        return (try_growth(GROWN_WRAPS, t)
            && try_growth(GROWN_HUGE + rules_below(&r, 1001), t));
    return (try_growth(turn == 3 ? 100 : 110 + rules_below(&r, 190), t));
}
