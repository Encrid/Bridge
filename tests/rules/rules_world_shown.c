/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** All slices of a split system see 1 query: docs/extern/bridge_abi.h.md, *A
** split system*. The first system lists the entities whose target has a
** reference too. The second one walks the smaller of 2 sparse sets, and each
** slice makes the first set larger at each run. So the barrier of a phase can
** change the set, with no new table, and the model counts the rows of both.
** [budget] systems is less than the slices, so the pool has more jobs than that.
*/
constexpr uint32_t SHOWN_ENTITIES = 12;
constexpr uint32_t SHOWN_FRAMES = 8;
constexpr uint32_t SHOWN_MORE = 16;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[3] = { "pa:Near", "pa:Far", "pa:To" };

typedef struct {
    plan_world_t w;
    uint32_t slices;
    uint32_t threads;
    uint32_t systems;
    uint64_t ids[SHOWN_ENTITIES];
    uint32_t to[SHOWN_ENTITIES];
    bool held[3][SHOWN_ENTITIES];
    uint32_t more[2];
} shown_t;

static void set_threads(host_t *h, void *ud)
{
    const shown_t *s = ud;

    h->cfg.threads = s->threads;
    h->cfg.budget.systems = s->systems;
}

static bool open_world(shown_t *s)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .split = (uint8_t)s->slices };
    plan_t p = {};

    s->w.set = set_threads;
    s->w.ud = s;
    plan_add(&p, "t 1 2 4 4 pa:Near { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:Far { uint32_t v; }");
    plan_add(&p, "t 1 1 8 8 pa:To { bridge_ref_clear_t to; }");
    plan_add(&p, "g 0 pa:None 0 1");
    plan_add(&p, "k update %u 2.1.%u,2.1.%u - 0", BRIDGE_RUN_SPLIT,
        BRIDGE_AND, BRIDGE_TARGET_AND);
    plan_add(&p, "k present %u 0.1.1,1.1.1 - 0", BRIDGE_RUN_SPLIT);
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !bridge_spawn(s->w.h.w, ME, s->ids, SHOWN_ENTITIES));
}

/* Gives or takes 1 of the types for each of some entities. */
static bool change(shown_t *s, rules_rng_t *r)
{
    static const uint32_t zero;
    bridge_edit_t e[SHOWN_ENTITIES] = {};
    const uint32_t count = 1 + rules_below(r, SHOWN_ENTITIES);
    uint32_t i;
    uint32_t k;

    for (uint32_t n = 0; n < count; n++) {
        i = rules_below(r, SHOWN_ENTITIES);
        k = rules_below(r, 3);
        s->held[k][i] = rules_below(r, 3) != 0;
        if (k == 2 && s->held[k][i])
            s->to[i] = rules_below(r, SHOWN_ENTITIES);
        e[n] = (bridge_edit_t){ s->held[k][i] ? BRIDGE_EDIT_ATTACH
            : BRIDGE_EDIT_DETACH, plan_find_type(s->w.h.w, NAMES[k]),
            s->ids[i], k < 2 ? (const void *)&zero
            : &s->ids[s->to[i]] };
    }
    return (!bridge_write(s->w.h.w, ME, e, count));
}

/* Gives the second set to new entities. */
static bool add_far(shown_t *s, uint32_t count)
{
    static const uint32_t zero;
    bridge_edit_t e[SHOWN_MORE] = {};
    uint64_t ids[SHOWN_MORE];

    for (uint32_t i = 0; i < count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            NAMES[1]), 0, &zero };
    if (bridge_spawn(s->w.h.w, ME, ids, count))
        return (false);
    for (uint32_t i = 0; i < count; i++)
        e[i].id = ids[i];
    s->more[1] += count;
    return (!bridge_write(s->w.h.w, ME, e, count));
}

/* How many rows the smaller set has. */
static uint32_t count_walked(const shown_t *s)
{
    uint32_t n[2] = { s->more[0], s->more[1] };

    for (uint32_t i = 0; i < SHOWN_ENTITIES; i++) {
        n[0] += s->held[0][i];
        n[1] += s->held[1][i];
    }
    return (n[0] < n[1] ? n[0] : n[1]);
}

/* How many entities name one that has a reference. */
static uint32_t count_aimed(const shown_t *s)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < SHOWN_ENTITIES; i++)
        n += s->held[2][i] && s->held[2][s->to[i]];
    return (n);
}

static bool judge(shown_t *s, const char *phase, uint32_t want,
    rules_try_t *t)
{
    const plan_record_t *first = nullptr;
    const plan_record_t *k = plan_heard.r;
    uint32_t ran = 0;
    bool same = true;

    plan_forget();
    if (bridge_run_phase(s->w.h.w, phase))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "ran"))
            continue;
        first = first ? first : &k[i];
        same &= k[i].arg[0] == first->arg[0] && k[i].arg[1] == first->arg[1];
        ran++;
    }
    s->more[0] += s->slices;
    return ((same && ran == s->slices && first->arg[0] == want) || kept_fail(t, "%u of %u slices ran in "
        "%s, the first one saw %u, and %u are right: %s", ran, s->slices,
        phase, first ? first->arg[0] : 0, want, same ? "each saw this"
        : "another one saw something else"));
}

bool rules_shown(rules_rng_t *r, rules_try_t *t)
{
    static shown_t s;
    static uint32_t more;
    bool ok;

    s = (shown_t){ .w = { .wide = true }, .slices = 3 + rules_below(r, 3),
        .threads = 1 + (uint32_t)(t->seed % 4), .systems = 2 };
    ok = open_world(&s) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t f = 0; ok && f < SHOWN_FRAMES; f++)
        ok = ((change(&s, r) && add_far(&s, 1 + rules_below(r, SHOWN_MORE)))
            || kept_fail(t, "no change: %s",
            plan_heard.error)) && judge(&s, "update", count_aimed(&s), t)
            && judge(&s, "present", count_walked(&s), t);
    plan_close(&s.w);
    more += s.threads > 1;
    rules_need("a level with more jobs than [budget] systems", more);
    return (ok);
}
