/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_kept_exact.h"

static const char ME[] = "pa:one@0.1.0";

/* T0 and T1 are in tables. T2 and T3 are sparse sets. M is a message. */
bool changes_open(changes_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    char name[16];
    plan_t p = {};

    for (uint32_t k = 0; k < CHANGES_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", 1 + k / 2, k);
    plan_add(&p, "t 1 %u 4 4 pa:M { uint32_t v; }", (uint32_t)BRIDGE_MESSAGE);
    s->w.wide = true;
    if (plan_open(&s->w) || plan_load(&s->w, &p, &m))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    s->message = plan_find_type(s->w.h.w, "pa:M");
    for (uint32_t k = 0; k < CHANGES_TYPES; k++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", k);
        s->types[k] = plan_find_type(s->w.h.w, name);
    }
    return (true);
}

/* Applies 1 edit in the model: a set changes by its rows or by a value. */
static void apply(changes_t *s, uint32_t e, uint32_t k,
    enum bridge_edit_kind kind)
{
    const bool own = kind == BRIDGE_EDIT_ATTACH || s->has[e][k];
    uint32_t left = 0;

    s->changed[k] |= own;
    for (uint32_t i = 0; kind == BRIDGE_EDIT_DESTROY && i < CHANGES_TYPES;
        i++) {
        s->changed[i] |= s->has[e][i];
        s->has[e][i] = false;
    }
    s->has[e][k] = kind == BRIDGE_EDIT_ATTACH;
    for (uint32_t i = 0; i < CHANGES_ENTITIES; i++)
        left += s->has[i][k];
    s->emptied += k > 1 && own && !left;
}

/* Makes 1 write of 1 edit. An entity that is gone comes again first. */
static bool edit(changes_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const enum bridge_edit_kind kinds[8] = { BRIDGE_EDIT_DESTROY,
        BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_ATTACH,
        BRIDGE_EDIT_DETACH, BRIDGE_EDIT_DETACH, BRIDGE_EDIT_DETACH,
        BRIDGE_EDIT_DETACH };
    const enum bridge_edit_kind kind = kinds[rules_below(r, 8)];
    const uint32_t k = rules_below(r, CHANGES_TYPES);
    const uint32_t e = rules_below(r, k > 1 ? 2 : CHANGES_ENTITIES);
    const uint32_t value = rules_below(r, 1000);
    bridge_edit_t x = { kind, s->types[k], s->ids[e], &value };

    if (!s->ids[e]) {
        (void)bridge_spawn(s->w.h.w, ME, &s->ids[e], 1);
        return (true);
    }
    if (kind == BRIDGE_EDIT_DESTROY)
        s->ids[e] = 0;
    apply(s, e, k, kind);
    return (!bridge_write(s->w.h.w, ME, &x, 1) || kept_fail(t, "a write was "
        "refused: %s", plan_heard.error));
}

/* The list of an interval of 1 to 4 writes. */
static bool step(changes_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t since = (uint32_t)bridge_read_tick(s->w.h.w);
    changes_shown_t was;
    bool ok = true;

    s->edits = 1 + rules_below(r, 4);
    memset(s->changed, 0, sizeof(s->changed));
    changes_show(s, &was);
    for (uint32_t i = 0; ok && i < s->edits; i++)
        ok = edit(s, r, t);
    return (ok && changes_judge(s, since, &was, t));
}

static void set_tables(host_t *h, void *)
{
    h->cfg.budget.tables = 1;
    h->cfg.budget.sparse_sets = 2;
}

/* A second module gets a system over the tables, and the query of a host too. */
static bool walks(changes_t *s)
{
    const plan_module_t two = { .identity = "pa:two@0.1.0",
        .file = "planned-two" };
    const bridge_system_term_t term = { .type = s->types[0],
        .access = BRIDGE_READ, .oper = BRIDGE_AND };
    const bridge_match_t query = { &term, 1, 0 };
    uint64_t id = 0;
    plan_t p = {};

    plan_add(&p, "f pa:T0 4");
    plan_add(&p, "s update 0.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND);
    return (!plan_load(&s->w, &p, &two)
        && bridge_match(s->w.h.w, &query, &id, 1) == 1 && id == s->ids[0]);
}

/*
** A world with as many tables as it has room for, the last of them of a
** sparse set. Only the table of T0 has rows that changed. An image of the world
** with no table takes them all away, and the same edits give the same again.
*/
static bool fill(rules_try_t *t)
{
    static changes_t s;
    bridge_changed_t list[CHANGES_SEEN];
    bridge_edit_t e[3];
    const uint32_t value = 7;
    rules_bytes_t none = {};
    uint32_t rows = 0;
    int n = 0;
    bool ok;

    s = (changes_t){ .w = { .set = set_tables } };
    ok = changes_open(&s, t) && !bridge_spawn(s.w.h.w, ME, s.ids, 3);
    if (ok)
        none = rules_take(s.w.h.w, -1);
    for (uint32_t i = 0; i < 3; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s.types[i ? 1 + i : 0],
            s.ids[i], &value };
    for (uint32_t turn = 0; turn < 2; turn++) {
        ok = ok && none.at && rows == turn && (!turn || !bridge_apply_image(
            s.w.h.w, none.at, (uint64_t)none.len));
        ok = ok && !bridge_write(s.w.h.w, ME, e, 3);
        n = ok ? bridge_read_changes(s.w.h.w, 0, list, CHANGES_SEEN) : 0;
        for (int i = 0; i < n; i++)
            rows += list[i].table && list[i].type == BRIDGE_CHANGED_ROWS;
    }
    ok = ok && rules_takes_own(s.w.h.w) && walks(&s);
    free(none.at);
    plan_close(&s.w);
    return ((ok && rows == 2) || kept_fail(t, "a world with 1 table has %u "
        "tables with rows that changed, 1 in each of 2 turns: %s", rows,
        plan_heard.error));
}

/* A second world that takes an image of the first lists the same. */
static bool copy(const changes_t *s, rules_try_t *t)
{
    static changes_t other;
    bridge_changed_t a[CHANGES_SEEN] = {};
    bridge_changed_t b[CHANGES_SEEN] = {};
    rules_bytes_t image = rules_take(s->w.h.w, -1);
    bool ok = true;

    other = (changes_t){};
    ok = changes_open(&other, t) && !bridge_apply_image(other.w.h.w, image.at,
        (uint64_t)image.len);
    for (uint32_t since = 0; ok && since < 64; since++) {
        memset(b, 0, sizeof(b));
        memset(a, 0, sizeof(a));
        ok = bridge_read_changes(s->w.h.w, since, a, CHANGES_SEEN)
            == bridge_read_changes(other.w.h.w, since, b, CHANGES_SEEN)
            && !memcmp(a, b, sizeof(a));
    }
    plan_close(&other.w);
    free(image.at);
    return (ok || kept_fail(t, "the world that took an image lists other "
        "changes"));
}

/*
** bridge_read_changes lists a sparse set when a value or a row of it
** changed, also with its last row, and a table when its rows changed. So it
** does in a world that took the image, and at each age of the world. Before
** the first write, it lists nothing since the tick of the new world:
** docs/extern/bridge.h.md.
*/
bool rules_changes(rules_try_t *t)
{
    static changes_t s;
    static const changes_shown_t none;
    static uint32_t ages[2];
    rules_rng_t r = { t->seed ^ 0x4be98134a5976fd3ull };
    bool ok;

    s = (changes_t){};
    ok = changes_open(&s, t) && changes_judge(&s, 0, &none, t);
    for (uint32_t i = 0; ok && i < 96; i++)
        ok = (rules_below(&r, 6) || kept_age(&s.w, &r, ages, t))
            && step(&s, &r, t);
    ok = ok && copy(&s, t) && fill(t) && changes_open_late(&r, t)
        && changes_move_nothing(t) && kept_exact(&r, t)
        && kept_vast(&r, t);
    if (ok && !s.emptied)
        ok = kept_fail(t, "no sparse set lost its last row");
    plan_close(&s.w);
    return (ok);
}
