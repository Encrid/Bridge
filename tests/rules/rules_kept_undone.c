/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

constexpr uint32_t UNDONE = 2;
constexpr uint32_t UNDONE_IDS = 6;
constexpr uint32_t UNDONE_TYPES = 4;

/*
** Where the new instance fails: at a type that it states 2 ways, after ids that
** it spawned, or at 2 systems with no order, after its `reload` worked.
*/
enum undone_way { UNDONE_TYPE, UNDONE_IDS_TAKEN, UNDONE_SYSTEMS, UNDONE_WAYS };

/*
** Each of count modules has 3 types for its systems, and pa:To or pb:To, which
** names an entity. With leads, a system picks the smaller of 2 sparse sets, and
** another one lists the ids whose target has the first type. Both are skipped
** while they are idle. The module bad is the one that is refused.
*/
typedef struct {
    plan_world_t w;
    uint32_t count;
    uint32_t bad;
    enum undone_way way;
    bool leads;
    bool grows;
} undone_t;

static void fail_plan(plan_t *p, const undone_t *s, char x)
{
    if (s->way == UNDONE_TYPE)
        plan_add(p, "t 1 1 8 8 p%c:T0 { uint64_t v; }", x);
    if (s->way == UNDONE_IDS_TAKEN)
        plan_add(p, "c 6 1 %u,0,0,0,%u,1,0,5", (uint32_t)PLAYED_SPAWN,
            (uint32_t)PLAYED_ATTACH);
    if (s->way != UNDONE_TYPE)
        plan_add(p, "s update 0.2.%u - -", (uint32_t)BRIDGE_AND);
}

static void make_plan(plan_t *p, const undone_t *s, uint32_t i, bool next)
{
    const char x = (char)('a' + i);

    *p = (plan_t){};
    for (uint32_t k = 0; k + 1 < UNDONE_TYPES; k++)
        plan_add(p, "t 1 %u 4 4 p%c:T%u { uint32_t v; }", k
            ? (uint32_t)BRIDGE_SPARSE_SET : (uint32_t)BRIDGE_TABLE, x, k);
    plan_add(p, "t 1 1 8 8 p%c:T3 { bridge_ref_clear_t to; }", x);
    if (next && s->grows)
        plan_add(p, "t 1 1 4 4 p%c:New { uint32_t v; }", x);
    plan_add(p, "n 1");
    plan_add(p, "s update 0.1.%u - -", (uint32_t)BRIDGE_AND);
    if (s->leads) {
        plan_add(p, "s update 1.1.%u,2.1.%u - -", (uint32_t)BRIDGE_AND,
            (uint32_t)BRIDGE_AND);
        plan_add(p, "s update 3.1.%u,0.1.%u - -", (uint32_t)BRIDGE_AND,
            (uint32_t)BRIDGE_TARGET_AND);
    }
    plan_add(p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    if (next && i == s->bad)
        fail_plan(p, s, x);
}

static bool load(undone_t *s)
{
    plan_t p;
    bool ok = !plan_open(&s->w);

    for (uint32_t i = 0; ok && i < s->count; i++) {
        plan_module_t m = plan_pair(i, false);

        m.spawns = 8;
        make_plan(&p, s, i, false);
        ok = !plan_load(&s->w, &p, &m);
    }
    return (ok);
}

/* Each entity gets a part of the types, and names one of the entities. */
static bool give(undone_t *s, uint32_t i, rules_rng_t *r)
{
    bridge_edit_t e[UNDONE_IDS * UNDONE_TYPES];
    uint64_t ids[UNDONE_IDS];
    uint64_t v[UNDONE_IDS * UNDONE_TYPES];
    char name[] = "pa:T0";
    uint32_t n = 0;

    name[1] = (char)('a' + i);
    if (bridge_spawn(s->w.h.w, plan_who[i], ids, UNDONE_IDS))
        return (false);
    for (uint32_t k = 0; k < UNDONE_IDS * UNDONE_TYPES; k++) {
        const uint32_t type = k % UNDONE_TYPES;

        if (k >= UNDONE_TYPES && !rules_below(r, 3))
            continue;
        name[4] = (char)('0' + type);
        v[n] = type == 3 ? ids[rules_below(r, UNDONE_IDS)]
            : rules_below(r, 100);
        e[n] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            name), ids[k / UNDONE_TYPES], &v[n] };
        n++;
    }
    return (!bridge_write(s->w.h.w, plan_who[i], e, n));
}

static int reload(undone_t *s)
{
    plan_module_t m[UNDONE];
    plan_t p[UNDONE];

    for (uint32_t i = 0; i < s->count; i++) {
        m[i] = plan_pair(i, true);
        m[i].spawns = 8;
        make_plan(&p[i], s, i, true);
    }
    return (plan_reload(&s->w, p, m, s->count));
}

/* The systems of each module that ran in 1 phase. */
static bool count_runs(undone_t *s, uint32_t ran[UNDONE])
{
    plan_forget();
    if (bridge_run_phase(s->w.h.w, "update"))
        return (false);
    for (uint32_t i = 0; i < s->count; i++)
        ran[i] = plan_count_said("ran", plan_who[i]);
    return (true);
}

/*
** The reload is refused where its way says, and for that reason only: so the
** systems of the old instances stood aside, and the new one declared types and
** systems. An id is taken before the refusal only where the way says so.
*/
static bool try_reload(undone_t *s, const char *what, rules_try_t *t)
{
    char why[128];
    uint32_t made;

    (void)snprintf(why, sizeof(why), "'p%c:T0' %s", 'a' + (int)s->bad, s->way
        == UNDONE_TYPE ? "has another component layout here" : "in phase "
        "'update', one of them writing it, and their module states no order of "
        "them");
    plan_forget();
    if (!reload(s))
        return (kept_fail(t, "%s works", what));
    if (!plan_said(why))
        return (kept_fail(t, "%s has another reason than '%s': %s", what, why,
            plan_heard.error));
    made = plan_count_said("made", plan_who[s->bad]);
    return (made == (s->way == UNDONE_IDS_TAKEN) || kept_fail(t, "%s made %u "
        "ids", what, made));
}

static bool refuse(undone_t *s, rules_try_t *t)
{
    uint32_t ran[2][UNDONE] = {};
    rules_bytes_t was = {};
    rules_bytes_t is = {};
    char what[96];
    bool ok = count_runs(s, ran[0]) || kept_fail(t, "no phase: %s",
        plan_heard.error);

    (void)snprintf(what, sizeof(what), "a reload of %u that is refused at %u, "
        "%s a lead", s->count, (uint32_t)s->way, s->leads ? "with" : "without");
    if (ok)
        was = rules_take(s->w.h.w, -1);
    ok = ok && try_reload(s, what, t);
    if (ok)
        is = rules_take(s->w.h.w, -1);
    ok = ok && rules_same(was, is, t, what);
    ok = ok && ((count_runs(s, ran[1]) && !memcmp(ran[0], ran[1],
        sizeof(ran[0]))) || kept_fail(t, "%u and %u systems ran, and after %s "
            "it is %u and %u", ran[0][0], ran[0][1], what, ran[1][0],
            ran[1][1]));
    free(was.at);
    free(is.at);
    return (ok);
}

/*
** A refused reload leaves the image as it was, with no barrier between, for 1
** module and for a list. So 2 peers of which 1 refused a reload have 1 checksum.
** Each system runs in the next phase as before: *bridge_reload* of
** docs/extern/bridge.h.md.
*/
bool rules_kept_undone(uint32_t turn, rules_rng_t *r, rules_try_t *t)
{
    static undone_t s;
    bool ok;

    s = (undone_t){ .w = { .wide = true, .roomy = true }, .count = 1
        + turn % UNDONE, .way = turn / 2 % UNDONE_WAYS, .leads
        = rules_below(r, 2), .grows = rules_below(r, 2) };
    s.bad = rules_below(r, s.count);
    ok = load(&s);
    for (uint32_t i = 0; ok && i < s.count; i++)
        ok = give(&s, i, r);
    ok = (ok || kept_fail(t, "no world: %s", plan_heard.error))
        && refuse(&s, t);
    plan_close(&s.w);
    return (ok);
}
