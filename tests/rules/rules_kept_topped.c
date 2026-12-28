/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** A world where each id, each table, each system and each term of the budget
** is in use, and each entity is in the last sparse set. So each walk over them
** ends at the last place of its array, and the test build has no byte after it.
** The world gives each cell, checks its columns, counts the rows of a toggle
** that are off, takes a delta with 1 of its pages, and refuses an image that
** names the first table or the first entity after the last one.
*/
constexpr uint32_t TOPPED_TYPES = 4;
constexpr uint32_t TOPPED_TABLES = 4;
constexpr uint32_t TOPPED_SYSTEMS = 2;
constexpr uint32_t TOPPED_TERMS = 4;
constexpr uint32_t TOPPED_IDS = 64;
constexpr uint32_t TOPPED_MOST = 3 * TOPPED_IDS;
static_assert(TOPPED_IDS % KEPT_STEP == 0);
/* With the empty table and the set: each array of 4 bytes ends there too. */
static_assert((TOPPED_TABLES + 2) * sizeof(uint32_t) % KEPT_STEP == 0);
constexpr uint32_t TOPPED_SPAWNS = 8;
constexpr uint32_t TOPPED_GONE = 12;

enum { TOPPED_ROW, TOPPED_LIT, TOPPED_A, TOPPED_LAST };

static const char ME[] = "pa:one@0.1.0";
static const char NOT_SEATED[] = "an entity of the index is not where its "
    "table";

typedef struct {
    plan_world_t w;
    uint32_t entities;
    uint32_t types[TOPPED_TYPES];
    uint64_t ids[TOPPED_MOST];
    uint32_t off;
} topped_t;

static void set_topped(host_t *h, void *ud)
{
    const topped_t *s = ud;

    h->cfg.budget.entities = s->entities;
    h->cfg.budget.tables = TOPPED_TABLES;
    h->cfg.budget.systems = TOPPED_SYSTEMS;
    h->cfg.budget.terms = TOPPED_TERMS;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.validate = BRIDGE_TRUE;
}

/*
** Each type of 1 number. The second one is a toggle, or then a plain one. The
** last system reads no table, and each of its terms is a BRIDGE_NOT.
*/
static bool load(topped_t *s, bool again)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .spawns = TOPPED_SPAWNS, .reload = again };
    plan_t p = {};

    plan_add(&p, "t 1 %u 4 4 pa:Row { uint32_t v; }", (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "t 1 %u 4 4 pa:Lit { uint32_t v; }", (uint32_t)(again
        ? BRIDGE_TABLE : BRIDGE_TOGGLE));
    plan_add(&p, "t 1 %u 4 4 pa:Last { uint32_t v; }",
        (uint32_t)BRIDGE_SPARSE_SET);
    plan_add(&p, "t 1 %u 4 4 pa:A { uint32_t v; }", (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "t 1 %u 4 4 pa:B { uint32_t v; }", (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "s update 0.1.2,1.1.2,3.1.2,4.1.2 - -");
    return (!plan_load(&s->w, &p, &m));
}

/* Each entity is in 1 of the tables, and in the set. Some that stay are off. */
static bool fill(topped_t *s, rules_rng_t *r)
{
    static uint32_t value[TOPPED_MOST];
    static bridge_edit_t e[4 * TOPPED_MOST];
    static const uint32_t OFF = 0;
    uint32_t n = 0;

    s->types[TOPPED_ROW] = plan_find_type(s->w.h.w, "pa:Row");
    s->types[TOPPED_LIT] = plan_find_type(s->w.h.w, "pa:Lit");
    s->types[TOPPED_A] = plan_find_type(s->w.h.w, "pa:A");
    s->types[TOPPED_LAST] = plan_find_type(s->w.h.w, "pa:Last");
    s->off = 0;
    for (uint32_t i = 0; i + 1 < s->entities; i += TOPPED_SPAWNS)
        if (bridge_spawn(s->w.h.w, ME, &s->ids[i], i + TOPPED_SPAWNS
            < s->entities ? TOPPED_SPAWNS : s->entities - 1 - i)
            || bridge_run_phase(s->w.h.w, "update"))
            return (false);
    for (uint32_t i = 0; i + 1 < s->entities; i++) {
        value[i] = i + 1;
        for (uint32_t k = 0; k < TOPPED_TYPES; k++)
            if (k == TOPPED_LAST || (i % TOPPED_TABLES + 1) >> k & 1)
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
                    s->ids[i], &value[i] };
        if (i < TOPPED_GONE || !((i % TOPPED_TABLES + 1) >> TOPPED_LIT & 1)
            || rules_below(r, 2))
            continue;
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_TOGGLE, s->types[TOPPED_LIT],
            s->ids[i], &OFF };
        s->off++;
    }
    return (!bridge_write(s->w.h.w, ME, e, n));
}

/* The host reads the cell of each entity, in their order. */
static bool judge_cells(const topped_t *s, rules_try_t *t)
{
    static bridge_cell_t cells[TOPPED_MOST];
    const int n = bridge_read_cells(s->w.h.w, s->types[TOPPED_LAST], cells,
        TOPPED_MOST);
    uint32_t right = 0;

    for (uint32_t i = 0; i + 1 < s->entities && n == (int)s->entities - 1; i++)
        right += cells[i].id == s->ids[i]
            && *(const uint32_t *)cells[i].value == i + 1;
    return (right == s->entities - 1 || kept_fail(t, "of %u cells of a full "
        "world, %u of %d are right", s->entities - 1, right, n));
}

/* The systems read all rows, and no column changed with no word of it. */
static bool judge_run(const topped_t *s, rules_try_t *t)
{
    plan_forget();
    return ((!bridge_run_phase(s->w.h.w, "update") && !plan_heard.strange
        && plan_count_said("ran", ME) == TOPPED_SYSTEMS && !plan_heard.error[0])
        || kept_fail(t, "a full world does not run: %s", plan_heard.error));
}

/*
** Applies an image with a wrong fact of the index. With table, an entity names
** the first table after the last one. With stale, the entity that a removal
** moved names the row that it left. Else the last free entity names the first
** one after the index.
*/
static bool try_forged(const topped_t *s, const char *kind, uint32_t e,
    uint32_t word, uint32_t value, rules_try_t *t)
{
    const rules_bytes_t good = rules_take(s->w.h.w, -1);
    const rules_bytes_t bad = rules_guard(good.at, good.len);
    const char *want = word ? "the free entities do not form one list"
        : NOT_SEATED;
    uint64_t len;
    bool ok = bad.at != nullptr;

    if (*kind == 's')
        want = NOT_SEATED;
    if (ok)
        spoil_body(bad, 2, &len)[2 + 3ull * e + word] = value;
    plan_forget();
    ok = ok && bridge_apply_image(s->w.h.w, bad.at, (uint64_t)bad.len) == 1
        && plan_said(want);
    rules_unguard(bad);
    free(good.at);
    return (ok || kept_fail(t, "an image with a wrong %s at %u is not "
        "refused with '%s': %s", kind, e, want, plan_heard.error));
}

/* The free entity whose next one is none, or 0. */
static uint32_t find_end(rules_bytes_t b)
{
    uint64_t len;
    const uint32_t *index = spoil_body(b, 2, &len);
    uint32_t e = index[1];

    while (e && index[3 + 3ull * e])
        e = index[3 + 3ull * e];
    return (e);
}

/*
** The first entities go, more of them than the module holds for its spawns. The
** last rows of the first table take their rows, and the row after its end still
** names the last one of these. A delta since then has 1 page of the index, and
** the world with the image from before it takes both.
*/
static bool judge_gone(const topped_t *s, rules_try_t *t)
{
    const uint32_t rows = (s->entities - 2) / TOPPED_TABLES + 1
        - TOPPED_GONE / TOPPED_TABLES;
    const uint32_t moved = (uint32_t)s->ids[rows * TOPPED_TABLES];
    bridge_edit_t e[TOPPED_GONE];
    rules_bytes_t b[3] = { rules_take(s->w.h.w, -1) };
    const uint32_t tick = (uint32_t)bridge_read_tick(s->w.h.w);
    bool ok;

    for (uint32_t i = 0; i < TOPPED_GONE; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[i], nullptr };
    ok = !bridge_write(s->w.h.w, ME, e, TOPPED_GONE);
    b[1] = rules_take(s->w.h.w, tick);
    b[2] = rules_take(s->w.h.w, -1);
    ok = ok && try_forged(s, "stale row", moved, 1, rows, t)
        && try_forged(s, "table", moved, 0, TOPPED_TABLES + 2, t)
        && try_forged(s, "free entity", find_end(b[2]), 1, s->entities, t);
    ok = ok && ((!bridge_apply_image(s->w.h.w, b[0].at, (uint64_t)b[0].len)
        && !bridge_apply_image(s->w.h.w, b[1].at, (uint64_t)b[1].len))
        || kept_fail(t, "a full world does not take its delta: %s",
            plan_heard.error));
    free(b[0].at);
    b[0] = rules_take(s->w.h.w, -1);
    ok = ok && rules_same(b[2], b[0], t, "after the delta of a full world");
    for (uint32_t i = 0; i < 3; i++)
        free(b[i].at);
    return (ok);
}

/* A reload makes the toggle a plain type, and tells how many rows are off. */
static bool judge_off(topped_t *s, rules_try_t *t)
{
    char want[PLAN_LINE];

    (void)snprintf(want, sizeof(want), "'pa:Lit' is a toggle that is off for "
        "%u rows", s->off);
    plan_forget();
    return ((!load(s, true) ? plan_said(want) : !s->off)
        || kept_fail(t, "a reload does not tell '%s': %s", want,
            plan_heard.error));
}

bool rules_kept_topped(rules_rng_t *r, rules_try_t *t)
{
    static topped_t s;
    bool ok;

    s.entities = TOPPED_IDS * (2 + rules_below(r, 2));
    s.w = (plan_world_t){ .wide = true, .set = set_topped, .ud = &s };
    ok = !plan_open(&s.w) && load(&s, false) && fill(&s, r);
    if (!ok)
        (void)kept_fail(t, "no full world: %s", plan_heard.error);
    ok = ok && judge_cells(&s, t) && judge_run(&s, t) && judge_gone(&s, t)
        && judge_off(&s, t);
    plan_close(&s.w);
    return (ok);
}
