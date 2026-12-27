/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "rules_kept.h"

/* The changes of a table that opens, and of one that a refused move opened. */
constexpr uint32_t OPENED_TYPES = 4;

static const char ME[] = "pa:one@0.1.0";

static bool give(changes_t *s, uint32_t e, uint32_t k)
{
    const uint32_t value = 7;
    const bridge_edit_t x = { BRIDGE_EDIT_ATTACH, s->types[k], s->ids[e],
        &value };

    return (!bridge_write(s->w.h.w, ME, &x, 1));
}

static void set_tables(host_t *h, void *)
{
    h->cfg.budget.tables = 2;
    h->cfg.budget.sparse_sets = 2;
}

static bool is_same(changes_t s[2], rules_try_t *t)
{
    rules_bytes_t b[2] = { rules_take(s[0].w.h.w, -1),
        rules_take(s[1].w.h.w, -1) };
    const bool ok = rules_same(b[0], b[1], t, "a table that opens after an "
        "image with fewer tables");

    free(b[0].at);
    free(b[1].at);
    return (ok);
}

static bool take_other(changes_t s[2])
{
    rules_bytes_t b = rules_take(s[0].w.h.w, -1);
    const bool ok = b.at && !bridge_apply_image(s[1].w.h.w, b.at,
        (uint64_t)b.len);

    free(b.at);
    return (ok);
}

/*
** An old world has 1 table. A young one with 2 tables takes its image. Then
** both open a sparse set, a table and a sparse set, up to the last place that
** [budget] gives. After each one, both give the same image. So a place holds
** nothing of a table that the image does not have, and nothing of the age of
** the young world: docs/extern/bridge.h.md, *bridge_apply_image*.
*/
bool changes_open_late(rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t LATE[3][2] = { { 1, 2 }, { 2, 1 }, { 2, 3 } };
    static changes_t s[2];
    const uint32_t tick = ((1 + rules_below(r, 6)) << 29)
        + rules_below(r, 1000);
    bool ok = true;

    for (uint32_t i = 0; i < 2; i++) {
        s[i] = (changes_t){ .w = { .set = set_tables } };
        ok = ok && changes_open(&s[i], t) && !bridge_spawn(s[i].w.h.w, ME,
            s[i].ids, 3) && give(&s[i], 0, 0) && (!i || give(&s[i], 1, 1));
    }
    ok = (ok && kept_pass(&s[0].w, tick, t) && take_other(s))
        || kept_fail(t, "no world with another age: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 3; i++) {
        for (uint32_t k = 0; ok && k < 2; k++)
            ok = give(&s[k], LATE[i][0], LATE[i][1])
                || kept_fail(t, "no table: %s", plan_heard.error);
        ok = ok && is_same(s, t);
    }
    plan_close(&s[0].w);
    plan_close(&s[1].w);
    return (ok);
}

static void set_three(host_t *h, void *)
{
    h->cfg.budget.tables = 3;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
    h->cfg.budget.direct_indexed = 1;
}

/* The first type moves out of the tables in the second plan. */
static int load(plan_world_t *w, bool moves)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .guarded = true, .reload = moves };
    plan_t p = {};

    for (uint32_t k = 0; k < OPENED_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", (uint32_t)(k
            || !moves ? BRIDGE_TABLE : BRIDGE_DIRECT_INDEXED), k);
    return (plan_load(w, &p, &m));
}

/*
** Each table that [budget] gives is in use, and the last one is empty. A
** reload moves a type out of 2 tables with rows. The first of them takes the
** place of the empty one, and the second has no place, so the reload is
** refused. Then no table has a change: *bridge_read_changes*.
*/
bool changes_move_nothing(rules_try_t *t)
{
    static const uint32_t GIVEN[5][2] = { { 0, 0 }, { 0, 1 }, { 1, 0 },
        { 1, 2 }, { 2, 3 } };
    static changes_t s;
    bridge_changed_t list[CHANGES_SEEN];
    bridge_edit_t e[5];
    const uint32_t value = 7;
    uint32_t since = 0;
    int n = -1;
    bool ok;

    s = (changes_t){ .w = { .wide = true, .set = set_three } };
    ok = !plan_open(&s.w) && !load(&s.w, false)
        && !bridge_spawn(s.w.h.w, ME, s.ids, 3);
    for (uint32_t i = 0; i < 5; i++) {
        char name[16];

        (void)snprintf(name, sizeof(name), "pa:T%u", GIVEN[i][1]);
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, ok ? plan_find_type(
            s.w.h.w, name) : 0, s.ids[GIVEN[i][0]], &value };
    }
    for (uint32_t i = 0; ok && i < 5; i += 2)
        ok = !bridge_write(s.w.h.w, ME, e + i, i < 4 ? 2 : 1);
    e[4].kind = BRIDGE_EDIT_DETACH;
    e[4].value = nullptr;
    ok = (ok && !bridge_write(s.w.h.w, ME, e + 4, 1)) || kept_fail(t,
        "no world with 3 tables: %s", plan_heard.error);
    if (ok) {
        since = (uint32_t)bridge_read_tick(s.w.h.w);
        plan_forget();
        ok = (load(&s.w, true) && plan_said("has no room for the rows"))
            || kept_fail(t, "a move with no table for it says \"%s\"",
                plan_heard.error);
    }
    if (ok)
        n = bridge_read_changes(s.w.h.w, since, list, CHANGES_SEEN);
    plan_close(&s.w);
    return (ok && (!n || kept_fail(t, "a refused move lists %d changes, the "
        "first in table %u", n, list[0].table)));
}
