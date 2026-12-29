/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** The rule of a late alloc or find, by *alloc* and *A split system* of
** docs/extern/bridge_abi.h.md. A module calls it in a system or in shutdown,
** at an unload or at a reload. Its share holds what is left of it after init.
** At a reload the new instance goes on after the used bytes of the old one,
** and the old one takes its bytes from there. A system that runs in slices
** fails, for the slices would call it in no order. A call that was refused in
** a system is no fault of the shutdown after it.
*/
constexpr uint32_t LATE_TIMES = 12;

/* When the call comes: in a system, at an unload or at a reload. */
enum late_when : uint32_t { LATE_RUN, LATE_UNLOAD, LATE_RELOAD };

/*
** The words of 8 bytes of each share, those that each init uses, and those of
** the call. A share has a used one before the call, so the call never gets the
** bytes at 0 of the arena.
*/
typedef struct {
    enum late_when when;
    bool find;
    enum bridge_run run;
    uint32_t split;
    uint32_t share[2];
    uint32_t used[2];
    uint32_t left;
    uint32_t words;
    char says[PLAN_LINE];
} late_t;

static void set_share(bridge_module_config_t *cfg, void *ud)
{
    const uint32_t *share = ud;

    cfg->persistent = *share ? 8ll * *share : BRIDGE_NONE;
}

/* The first call of a seed is a find of a system that runs in slices. */
static void draw(late_t *l, rules_rng_t *r, uint32_t turn)
{
    *l = (late_t){ .when = turn % 6 > 3 ? LATE_RELOAD : turn % 6 > 1
        ? LATE_UNLOAD : LATE_RUN, .find = turn % 6 == 0,
        .run = turn ? BRIDGE_RUN_SHARED + rules_below(r, 3)
        : BRIDGE_RUN_SPLIT, .split = 1 + !turn + rules_below(r, 3 - !turn), .words = 1 + rules_below(r, 4) };
    for (uint32_t i = 0; i < 2; i++) {
        l->share[i] = l->share[0] + rules_below(r, 8) * !!rules_below(r, 3);
        l->left = l->share[i] - l->used[0];
        if (l->left)
            l->used[i] = rules_below(r, l->left) + (l->left == l->share[i]);
    }
    l->left = l->share[l->when == LATE_RELOAD] - l->used[0]
        - (l->when == LATE_RELOAD ? l->used[1] : 0);
}

/* Writes the text of the refusal, or none for a call that is good. */
static void judge(late_t *l)
{
    const uint32_t of = l->when == LATE_RELOAD;
    const char *entry = l->find ? "find" : "alloc";

    if (l->when == LATE_RUN && l->run == BRIDGE_RUN_SPLIT && l->split > 1)
        snprintf(l->says, sizeof(l->says), "%s: 'sa' splits, and the slices "
            "of a system run at once, so the order of the call would not be "
            "fixed", entry);
    else if (!l->find && !l->share[of])
        snprintf(l->says, sizeof(l->says), "alloc: it stated that it keeps "
            "nothing in the persistent arena");
    else if (!l->find && l->words > l->left)
        snprintf(l->says, sizeof(l->says), "alloc: its persistent of %u bytes "
            "is exhausted", 8 * l->share[of]);
}

static bool load(plan_world_t *w, late_t *l, uint32_t which)
{
    const plan_module_t m = { .identity = which ? "pa:one@0.2.0"
        : "pa:one@0.1.0", .file = "planned", .split = (uint8_t)l->split,
        .guarded = true, .reload = which, .failures = BRIDGE_NO_LIMIT,
        .state = set_share, .ud = &l->share[which] };
    plan_t p = {};

    plan_add(&p, "t %u %u 0 1 pa:Few ", BRIDGE_TAG, BRIDGE_TABLE);
    plan_add(&p, "t %u %u 4 4 pa:Pos { uint32_t v; }", BRIDGE_STRUCT,
        BRIDGE_TABLE);
    plan_add(&p, "k update %u 0.1.1 - -", l->run);
    if (l->used[which])
        plan_add(&p, "m %u 0", 8 * l->used[which]);
    if (!which || l->when == LATE_RELOAD)
        plan_add(&p, "h %u %u %u", l->when != LATE_RUN, l->find, l->words);
    return (!plan_load(w, &p, &m));
}

/* A good call says what it got, 1 time: the bytes of it, all zero. */
static bool tells(const late_t *l, rules_try_t *t)
{
    const char *word = l->find ? "slot" : "kept";
    const uint32_t want = l->find ? 1 : 8 * l->words;
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(plan_heard.r[i].text, word))
            continue;
        n++;
        if (plan_heard.r[i].arg[0] != want || plan_heard.r[i].arg[1])
            return (kept_fail(t, "a late %s gives %u and %u, not %u and 0",
                word, plan_heard.r[i].arg[0], plan_heard.r[i].arg[1], want));
    }
    if (n != !l->says[0] || (l->says[0] && !plan_said(l->says)))
        return (kept_fail(t, "%u late calls (when %u) say \"%s\", and the last "
            "error is \"%s\", not \"%s\"", n, l->when, word, plan_heard.error,
            l->says));
    return (true);
}

static bool try_late(plan_world_t *w, late_t *l, rules_try_t *t)
{
    const char *ends = l->when == LATE_RELOAD ? "pa:one@0.2.0"
        : "pa:one@0.1.0";
    int got = 0;
    bool ok = load(w, l, 0) || kept_fail(t, "no load: %s",
        plan_heard.error);

    plan_forget();
    if (ok && l->when == LATE_RUN)
        got = bridge_run_phase(w->h.w, "update");
    else if (ok && l->when == LATE_RELOAD)
        ok = load(w, l, 1) || kept_fail(t, "no reload: %s",
            plan_heard.error);
    if (got && !l->says[0])
        return (kept_fail(t, "%s", plan_heard.error));
    if (ok && l->when != LATE_UNLOAD)
        ok = tells(l, t);
    plan_heard.error[0] = '\0';
    got = ok && bridge_unload(w->h.w, ends);
    if (got || (ok && l->when == LATE_RUN && plan_heard.error[0]))
        return (kept_fail(t, "an unload after the late call says: %s",
            plan_heard.error));
    return (ok && (l->when != LATE_UNLOAD || tells(l, t)));
}

bool rules_late(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 73 };
    late_t l;
    bool ok;

    w = (plan_world_t){ .wide = true };
    ok = !plan_open(&w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < LATE_TIMES; i++) {
        draw(&l, &r, i);
        judge(&l);
        ok = try_late(&w, &l, t);
    }
    plan_close(&w);
    ok = ok && rules_kept_removed(&r, t) && rules_kept_refilled(&r, t);
    printf("late: seed %llu: %u calls\n", (unsigned long long)t->seed,
        LATE_TIMES);
    return (ok);
}
