/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** Each entity of a chain has a table of its own, and goes with the one before
** it. So 1 barrier empties the tables one after the other. Each of them is kept
** for table_keep barriers, and an image that holds them is right. Then each one
** goes: docs/extern/bridge.h.md, *The empty tables*.
*/
constexpr uint32_t CHAIN_MOST = 5;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w[2];
    uint32_t len;
    uint32_t keeps;
} chain_t;

static void set_chain(host_t *h, void *ud)
{
    const chain_t *s = ud;

    h->cfg.table_keep = s->keeps;
}

static bool open_chain(chain_t *s)
{
    plan_t p = {};
    bool ok = true;

    plan_add(&p, "t 1 1 8 8 pa:Next { bridge_ref_cascade_t to; }");
    for (uint32_t k = 0; k < CHAIN_MOST; k++)
        plan_add(&p, "t 1 1 4 4 pa:T%u { uint32_t v; }", k);
    for (uint32_t i = 0; ok && i < 2; i++) {
        s->w[i] = (plan_world_t){ .wide = true, .set = set_chain, .ud = s };
        ok = plan_open_one(&s->w[i], i, &p, nullptr, 0);
    }
    return (ok);
}

/* The entity k has the type k, and a reference to the entity before it. */
static bool link_chain(chain_t *s, uint64_t *first)
{
    static const uint32_t VALUE = 7;
    bridge_edit_t e[2 * CHAIN_MOST];
    uint64_t ids[CHAIN_MOST];
    char name[8] = "pa:T0";
    uint32_t n = 0;

    if (bridge_spawn(s->w[0].h.w, ME, ids, s->len))
        return (false);
    for (uint32_t k = 0; k < s->len; k++) {
        name[4] = (char)('0' + k);
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w[0].h.w, name), ids[k], &VALUE };
        if (k)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w[0].h.w, "pa:Next"), ids[k], &ids[k - 1] };
    }
    *first = ids[0];
    return (!bridge_write(s->w[0].h.w, ME, e, n));
}

/* Each world has so many tables, and all of them are empty ones. */
static bool judge_chain(const chain_t *s, uint32_t want, rules_try_t *t)
{
    bridge_table_row_t rows[CHAIN_MOST + 1];
    uint32_t kept;
    int n;

    for (uint32_t i = 0; i < 2; i++) {
        n = bridge_list_tables(s->w[i].h.w, rows, CHAIN_MOST + 1);
        kept = 0;
        for (int k = 0; k < n && k <= (int)CHAIN_MOST; k++)
            kept += rows[k].kept && !rows[k].rows;
        if (n != (int)want || kept != want)
            return (kept_fail(t, "world %u: %d tables and %u empty ones, and "
                "not %u, after a chain of %u entities", i, n, kept, want,
                s->len));
    }
    return (true);
}

bool kept_chain(rules_rng_t *r, rules_try_t *t)
{
    static chain_t s;
    bridge_edit_t end = { .kind = BRIDGE_EDIT_DESTROY };
    bool ok;

    s = (chain_t){ .len = 2 + rules_below(r, CHAIN_MOST - 1),
        .keeps = 2 + rules_below(r, 3) };
    ok = (open_chain(&s) && link_chain(&s, &end.id)
        && !bridge_run_phase(s.w[0].h.w, "update")
        && !bridge_write(s.w[0].h.w, ME, &end, 1)) || kept_fail(t,
            "no chain: %s", plan_heard.error);
    ok = ok && kept_carry(&s.w[0], &s.w[1], -1, t)
        && judge_chain(&s, s.len, t);
    for (uint32_t i = 0; ok && i < s.keeps; i++)
        for (uint32_t k = 0; ok && k < 2; k++)
            ok = !bridge_run_phase(s.w[k].h.w, "update") || kept_fail(t,
                "no phase: %s", plan_heard.error);
    ok = ok && judge_chain(&s, 0, t);
    plan_close(&s.w[1]);
    plan_close(&s.w[0]);
    return (ok);
}
