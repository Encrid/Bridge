/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_levels.h"

constexpr uint32_t LEVELS_STEPS = 24;

static const char *const TYPES[LEVELS_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4" };

enum levels_reach { LEVELS_TOOK, LEVELS_CYCLE, LEVELS_LOOSE, LEVELS_REACHES };

static uint32_t reached[LEVELS_REACHES];

static void print_state(const levels_state_t *s)
{
    plan_t p;

    for (uint32_t i = 0; i < s->loaded; i++) {
        levels_plan(&s->m[s->order[i]], &p);
        printf("levels: %s\n", LEVELS_ID[s->order[i]]);
        for (uint32_t k = LEVELS_TYPES; k < p.count; k++)
            printf("levels:   %s\n", p.lines[k]);
    }
    for (uint32_t i = 0; i < s->pairs.count; i++)
        printf("levels: pair %s, %s\n", levels_name(s->pairs.pair[i][0]),
            levels_name(s->pairs.pair[i][1]));
}

/* The text of a refusal is that of the model, and it names the system of no. */
static bool says(const levels_refusal_t *no)
{
    if (!plan_said(no->text))
        return (false);
    for (uint32_t i = 0; no->cycle && i < LEVELS_NAMES; i++) {
        char name[32];

        snprintf(name, sizeof(name), "'%s' would run before itself",
            levels_name(i));
        if (no->in[i] && plan_said(name))
            return (true);
    }
    return (!no->cycle);
}

static bool judge_call(bool good, int refused, const levels_refusal_t *no,
    rules_try_t *t)
{
    reached[good ? LEVELS_TOOK : no->cycle ? LEVELS_CYCLE : LEVELS_LOOSE]++;
    if (good == !refused && (good || says(no)))
        return (true);
    return (kept_fail(t, "the call %s: %s; and the model %s: %s", refused
        ? "is refused" : "works", plan_heard.error, good ? "takes it"
        : "refuses it", good ? "" : no->text));
}

static int set_pairs(plan_world_t *w, const levels_pairs_t *p)
{
    bridge_order_t order[LEVELS_PAIRS];

    for (uint32_t i = 0; i < p->count; i++)
        order[i] = (bridge_order_t){ levels_name(p->pair[i][0]),
            levels_name(p->pair[i][1]) };
    return (bridge_set_order(w->h.w, order, p->count));
}

static bool try_pairs(plan_world_t *w, levels_state_t *s, rules_rng_t *r,
    rules_try_t *t)
{
    levels_state_t next = *s;
    levels_refusal_t no = {};
    bool good;

    levels_draw_pairs(&next.pairs, s, r);
    good = levels_judge_pairs(&next.pairs, &no) && levels_judge(&next, &no);
    if (judge_call(good, set_pairs(w, &next.pairs), &no, t)) {
        *s = good ? next : *s;
        return (true);
    }
    print_state(&next);
    return (false);
}

static uint32_t fewer;

/*
** The pairs of the world, less 1 that 2 systems need. They ran before it, so an
** order must look at them again to refuse the set.
*/
static bool try_fewer(plan_world_t *w, const levels_state_t *s, uint32_t from,
    rules_try_t *t)
{
    levels_state_t next = *s;
    levels_refusal_t no = {};

    if (!levels_drop_pair(&next.pairs, s, from))
        return (true);
    fewer++;
    plan_forget();
    if (judge_call(levels_judge(&next, &no), set_pairs(w, &next.pairs), &no, t))
        return (true);
    print_state(&next);
    return (false);
}

/* The systems of a module leave the order. */
static void leave(levels_state_t *s, uint32_t which)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < s->loaded; i++)
        if (s->order[i] != which)
            s->order[n++] = s->order[i];
    s->loaded = n;
    s->m[which].count = 0;
}

/* A module that reloads has its systems after those of the others. */
static bool try_load(plan_world_t *w, levels_state_t *s, uint32_t which,
    rules_rng_t *r, rules_try_t *t)
{
    static const char *const FILES[LEVELS_MODULES] = { "planned",
        "planned-two", "planned-three" };
    plan_module_t m = { .identity = LEVELS_ID[which], .file = FILES[which],
        .grants = TYPES, .grant_count = which ? LEVELS_TYPES : 0 };
    levels_state_t next;
    levels_refusal_t no = {};
    plan_t plan;
    bool good;

    m.reload = s->stopped[which] || s->m[which].count;
    next = *s;
    leave(&next, which);
    next.stopped[which] = false;
    next.order[next.loaded++] = which;
    levels_draw_module(&next.m[which], which, r);
    leave(s, which);
    s->stopped[which] = m.reload;
    levels_plan(&next.m[which], &plan);
    good = levels_judge(&next, &no);
    if (judge_call(good, plan_load(w, &plan, &m), &no, t)) {
        *s = good ? next : *s;
        return (true);
    }
    print_state(&next);
    return (false);
}

static void unload(plan_world_t *w, levels_state_t *s, uint32_t which)
{
    (void)bridge_unload(w->h.w, LEVELS_ID[which]);
    leave(s, which);
    s->stopped[which] = false;
}

/* Gives a new entity each type, so each observer hears and no one is idle. */
static bool attach_all(plan_world_t *w, const levels_state_t *s)
{
    static const uint32_t zero;
    const char *me = LEVELS_ID[s->order[0]];
    bridge_edit_t edits[LEVELS_TYPES];
    uint64_t id;

    if (bridge_spawn(w->h.w, me, &id, 1))
        return (false);
    for (uint32_t k = 0; k < LEVELS_TYPES; k++)
        edits[k] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
            plan_find_type(w->h.w, TYPES[k]), id, &zero };
    return (bridge_write(w->h.w, me, edits, LEVELS_TYPES) == 0);
}

/*
** The systems of a phase say something at their places, in the order. The tick
** moves 1 time at each of their levels, and at the barrier: *Changed columns* in
** docs/extern/bridge_abi.h.md.
*/
static bool judge_run(const levels_state_t *s, uint32_t phase, int64_t moved,
    rules_try_t *t)
{
    uint32_t names[LEVELS_NAMES];
    uint32_t level[LEVELS_NAMES];
    uint32_t ticks;
    const uint32_t n = levels_sort(s, phase, names, &ticks, level);
    int64_t last = -1;

    for (uint32_t i = 0; i < n; i++) {
        const char *full = levels_name(names[i]);
        const char *id = LEVELS_ID[names[i] / LEVELS_OWN];
        const plan_record_t *k = plan_heard.r;
        const plan_record_t *end = k + plan_heard.count;

        while (k < end && (strcmp(k->identity, id) || strcmp(k->system
            + strlen(k->system) - 2, full + strlen(full) - 2)))
            k++;
        if (k == end || (int64_t)k->place <= last)
            return (kept_fail(t, "'%s' runs at the place %d, and the model "
                "has it as number %u of phase %u, after the place %d", full,
                k == end ? -1 : (int)k->place, i, phase, (int)last));
        last = k->place;
    }
    return (moved == (int64_t)ticks + 1 || kept_fail(t, "the tick moves %lld "
        "times in phase %u, and the model has %u", (long long)moved, phase,
        ticks + 1));
}

/* The host sees the least level of each system and observer, after each step. */
static bool judge_levels(const plan_world_t *w, const levels_state_t *s,
    rules_try_t *t)
{
    bridge_system_row_t rows[LEVELS_NAMES];
    const int count = bridge_list_systems(w->h.w, rows, LEVELS_NAMES);
    uint32_t names[LEVELS_NAMES];
    uint32_t level[LEVELS_NAMES];
    uint32_t ticks;
    uint32_t found = 0;

    for (uint32_t phase = 0; phase < LEVELS_PHASES; phase++) {
        const uint32_t n = levels_sort(s, phase, names, &ticks, level);

        for (uint32_t i = 0; i < n; i++) {
            const char *full = levels_name(names[i]);
            int k = 0;

            while (k < count && (strcmp(rows[k].identity, LEVELS_ID[names[i]
                / LEVELS_OWN]) || strcmp(rows[k].name, full + strlen(full)
                - 2)))
                k++;
            if (k == count || rows[k].level != level[names[i]])
                return (kept_fail(t, "'%s' has the level %d, and the model "
                    "has %u", full, k == count ? -1 : (int)rows[k].level,
                    level[names[i]]));
            found++;
        }
    }
    return (found == (uint32_t)count || kept_fail(t, "the list has %d "
        "systems, and the model %u", count, found));
}

static bool run(plan_world_t *w, const levels_state_t *s, rules_try_t *t)
{
    static const char *const PHASES[2] = { "update", "present" };
    int64_t at = bridge_read_tick(w->h.w);
    bool ok = true;

    if (!s->loaded)
        return (true);
    plan_forget();
    if (!attach_all(w, s))
        return (kept_fail(t, "no write: %s", plan_heard.error));
    ok = judge_run(s, LEVELS_PHASES - 1, bridge_read_tick(w->h.w) - at, t);
    for (uint32_t p = 0; ok && p < 2; p++) {
        plan_forget();
        at = bridge_read_tick(w->h.w);
        ok = !bridge_run_phase(w->h.w, PHASES[p]) || kept_fail(t, "%s failed: "
            "%s", PHASES[p], plan_heard.error);
        ok = ok && judge_run(s, p, bridge_read_tick(w->h.w) - at, t);
    }
    if (!ok)
        print_state(s);
    return (ok);
}

/*
** Loads, reloads, unloads and new pairs: each is refused exactly by the
** reason of the model, and then the world runs as before it. Else each
** phase, and the observers, run in the order of the longest chains, at the
** levels that the list of the systems tells.
*/
bool rules_levels(rules_try_t *t)
{
    static plan_world_t w;
    static levels_state_t s;
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd72ull };
    uint32_t what;
    bool ok;

    w = (plan_world_t){};
    s = (levels_state_t){};
    memset(reached, 0, sizeof(reached));
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < LEVELS_STEPS; i++) {
        what = rules_below(&r, 12);
        plan_forget();
        if (what < 4)
            ok = try_pairs(&w, &s, &r, t);
        else if (what < 10)
            ok = try_load(&w, &s, what % LEVELS_MODULES, &r, t);
        else
            unload(&w, &s, rules_below(&r, LEVELS_MODULES));
        ok = ok && judge_levels(&w, &s, t) && run(&w, &s, t)
            && try_fewer(&w, &s, (uint32_t)t->seed + i, t);
    }
    plan_close(&w);
    if (ok && t->seed % 3 == 1)
        ok = kept_fill_words((uint32_t)(t->seed / 3), &r, t);
    printf("levels: seed %llu: %u taken, %u cycles, %u with no order\n",
        (unsigned long long)t->seed, reached[LEVELS_TOOK],
        reached[LEVELS_CYCLE], reached[LEVELS_LOOSE]);
    rules_need("a set less 1 pair that 2 systems need", fewer);
    return (ok);
}
