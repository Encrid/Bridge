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
    ok = (ok && kept_pass(&s[0].w, tick, t) && kept_give(&s[0].w, &s[1].w, t))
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

/*
** The entities of a move and the 2 types of each, 4 for none. The rest of the
** entities, from kept on, lose their last type before it, the last one first.
*/
typedef struct {
    uint32_t tables;
    uint32_t keep;
    uint32_t kept;
    uint32_t count;
    uint8_t given[5][2];
} opened_move_t;

static void set_move(host_t *h, void *ud)
{
    const opened_move_t *m = ud;

    h->cfg.budget.tables = m->tables;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.table_keep = m->keep;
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

/* Gives entity e its types, or takes them away. */
static bool write_types(changes_t *s, const opened_move_t *m, uint32_t e,
    bool gives)
{
    const uint32_t value = 7;
    bridge_edit_t x[2];
    uint32_t n = 0;
    char name[16];

    for (uint32_t i = 0; i < 2 && m->given[e][i] < OPENED_TYPES; i++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", m->given[e][i]);
        x[n++] = (bridge_edit_t){ gives ? BRIDGE_EDIT_ATTACH
            : BRIDGE_EDIT_DETACH, plan_find_type(s->w.h.w, name), s->ids[e],
            gives ? &value : nullptr };
    }
    return (!bridge_write(s->w.h.w, ME, x, n));
}

static bool open_move(changes_t *s, const opened_move_t *m)
{
    bool ok = !plan_open(&s->w) && !load(&s->w, false)
        && !bridge_spawn(s->w.h.w, ME, s->ids, m->count);

    for (uint32_t e = 0; ok && e < m->count; e++)
        ok = write_types(s, m, e, true);
    for (uint32_t e = m->count; ok && e > m->kept; e--)
        ok = write_types(s, m, e - 1, false);
    return (ok);
}

/*
** The empty tables take their rows again, each in turn. A new module sees the
** columns of each table as docs/extern/bridge_abi.h.md tells them.
*/
static bool goes_on(changes_t *s, const opened_move_t *m)
{
    const plan_module_t two = { .identity = "pa:two@0.1.0",
        .file = "planned-two" };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "s update 0.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND);
    ok = !plan_load(&s->w, &p, &two) && !bridge_run_phase(s->w.h.w, "update")
        && !plan_heard.strange;
    for (uint32_t e = m->kept; ok && e < m->count; e++)
        ok = write_types(s, m, e, true);
    return (ok);
}

/*
** Each table that [budget] gives is in use, or was. A reload moves a type out
** of the tables with rows. The first of them takes the place of an empty table,
** or goes into it, and the last one has no place, so the reload is refused. Then
** no table has a change: *bridge_read_changes*. The empty tables, and the places
** of those that are gone, are as before.
*/
static bool move_nothing(const opened_move_t *m, rules_try_t *t)
{
    static changes_t s;
    bridge_changed_t list[CHANGES_SEEN];
    uint32_t since = 0;
    int n = -1;
    bool ok;

    s = (changes_t){ .w = { .wide = true, .set = set_move,
        .ud = (void *)(uintptr_t)m } };
    ok = open_move(&s, m) || kept_fail(t, "no world with %u tables: %s",
        m->tables, plan_heard.error);
    if (ok) {
        since = (uint32_t)bridge_read_tick(s.w.h.w);
        plan_forget();
        ok = (load(&s.w, true) && plan_said("has no room for the rows"))
            || kept_fail(t, "a move with no table for it says \"%s\"",
                plan_heard.error);
    }
    if (ok)
        n = bridge_read_changes(s.w.h.w, since, list, CHANGES_SEEN);
    ok = ok && (!n || kept_fail(t, "a refused move lists %d changes, the "
        "first in table %u", n, list[0].table));
    plan_forget();
    ok = ok && (goes_on(&s, m) || kept_fail(t, "after a refused move, a "
        "world of %u tables does not go on: %s", m->tables,
        plan_heard.error));
    plan_close(&s.w);
    return (ok);
}

bool changes_move_nothing(rules_try_t *t)
{
    static const opened_move_t MOVES[3] = {
        { 3, 9, 2, 3, { { 0, 1 }, { 0, 2 }, { 3, 4 } } },
        { 3, 9, 2, 3, { { 0, 1 }, { 0, 2 }, { 1, 4 } } },
        { 5, 1, 3, 5, { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 } } }
    };

    return (move_nothing(&MOVES[0], t) && move_nothing(&MOVES[1], t)
        && move_nothing(&MOVES[2], t));
}
