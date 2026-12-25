/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_filtered.h"

static const char ME[] = "pa:one@0.1.0";
static const char *const PHASES[3] = { "update", "present", "later" };

static void set(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.phases = PHASES;
    h->cfg.phase_count = 3;
    h->cfg.table_keep = 1;
}

/* Finds the place of each system in the list of the host. */
static bool find_systems(filtered_t *f)
{
    bridge_system_row_t rows[2 * FILTERED_SYSTEMS];
    const int n = bridge_list_systems(f->w.h.w, rows, 2 * FILTERED_SYSTEMS);
    uint32_t found = 0;

    for (int i = 0; i < n; i++) {
        const uint32_t k = (uint32_t)(rows[i].name[strlen(rows[i].name) - 1]
            - 'a');

        if (k >= f->count)
            return (false);
        f->s[k].index = (uint32_t)i;
        found |= 1u << k;
    }
    return (found == (1u << f->count) - 1);
}

static bool load(filtered_t *f, bool again, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = again };
    char name[8];

    if (plan_load(&f->w, &f->plan, &m) || !find_systems(f))
        return (kept_fail(t, "no load: %s", plan_heard.error));
    for (uint32_t k = 0; k < FILTERED_TYPES; k++) {
        snprintf(name, sizeof(name), "pa:T%u", k);
        f->types[k] = plan_find_type(f->w.h.w, name);
    }
    for (uint32_t i = 0; i < f->count; i++)
        f->s[i].ran = false;
    return (true);
}

/* Applies the edit x of entity e in the model. */
static void follow(filtered_t *f, uint32_t e, uint32_t k,
    const bridge_edit_t *x, bool on)
{
    const uint32_t last = FILTERED_TYPES - 1;

    if (x->kind == BRIDGE_EDIT_ATTACH)
        filtered_give(f, e, k);
    if (x->kind == BRIDGE_EDIT_DETACH)
        filtered_move(f, e, f->has[e] & ~(1u << k));
    if (x->kind == BRIDGE_EDIT_DESTROY) {
        filtered_move(f, e, 0);
        f->ids[e] = 0;
    }
    if (x->kind == BRIDGE_EDIT_TOGGLE) {
        f->mark[f->has[e]][k] = f->now;
        f->on[e] = on;
    }
    f->on[e] = f->on[e] && (f->has[e] >> last & 1);
    f->now++;
}

/* The host makes 1 edit, which a barrier applies. A toggle comes after it. */
static bool edit(filtered_t *f, rules_rng_t *r, rules_try_t *t)
{
    static const enum bridge_edit_kind KINDS[6] = { BRIDGE_EDIT_ATTACH,
        BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_DETACH,
        BRIDGE_EDIT_TOGGLE, BRIDGE_EDIT_DESTROY };
    const uint32_t e = rules_below(r, FILTERED_ENTITIES);
    enum bridge_edit_kind kind = KINDS[rules_below(r, 6)];
    const uint32_t last = FILTERED_TYPES - 1;
    const uint32_t k = kind == BRIDGE_EDIT_TOGGLE ? last : rules_below(r,
        FILTERED_TYPES);
    const uint32_t value = !f->on[e];
    bridge_edit_t x;

    if (!f->ids[e])
        return (!bridge_spawn(f->w.h.w, ME, &f->ids[e], 1)
            || kept_fail(t, "no spawn: %s", plan_heard.error));
    if (kind == BRIDGE_EDIT_TOGGLE && !(f->has[e] >> last & 1))
        kind = BRIDGE_EDIT_ATTACH;
    x = (bridge_edit_t){ kind, f->types[k], f->ids[e], &value };
    if (bridge_write(f->w.h.w, ME, &x, 1))
        return (kept_fail(t, "no write: %s", plan_heard.error));
    follow(f, e, k, &x, value != 0);
    return (true);
}

static void count_ticks(filtered_t *f)
{
    f->tick += (uint32_t)((uint32_t)bridge_read_tick(f->w.h.w)
        - (uint32_t)f->tick);
}

/*
** Nothing changes for 1 or more times 2^29 ticks. A system that did not run
** for longer than 2^30 of them walks each table again. No age is near that.
*/
static bool age(filtered_t *f, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t late;
    uint32_t times = 1 + 4 * rules_below(r, 3);
    bool ok = true;

    count_ticks(f);
    for (uint32_t i = 0; i < f->count; i++)
        if (f->s[i].ran && f->tick - f->s[i].tick > 1u << 28)
            times = 3 + 4 * rules_below(r, 2);
    for (uint32_t i = 0; ok && i < times; i++) {
        while (ok && ((uint32_t)f->tick & 0x1fffffff) > 0x1ffffff0) {
            ok = !bridge_run_phase(f->w.h.w, "later");
            count_ticks(f);
        }
        ok = ok && kept_age(&f->w, r, t);
        count_ticks(f);
    }
    for (uint32_t i = 0; i < f->count; i++)
        late += f->s[i].ran && f->tick - f->s[i].tick > 1ull << 32;
    rules_need("a system that is off for 2^32 ticks", late);
    return (ok || kept_fail(t, "no tick: %s", plan_heard.error));
}

static bool step(filtered_t *f, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t what = rules_below(r, 24);
    const uint32_t i = rules_below(r, f->count);

    if (what < 12)
        return (edit(f, r, t));
    if (what == 12)
        return (load(f, true, t));
    if (what == 13)
        return (age(f, r, t));
    if (what < 16) {
        f->s[i].off = !f->s[i].off;
        return (!bridge_set_system(f->w.h.w, f->s[i].index, !f->s[i].off)
            || kept_fail(t, "no switch: %s", plan_heard.error));
    }
    count_ticks(f);
    plan_forget();
    if (bridge_run_phase(f->w.h.w, PHASES[what % 2]))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    return (filtered_judge(f, what % 2, t));
}

/*
** A system with a term of BRIDGE_CHANGED walks the tables of which a filtered
** column changed since its last run, and no other: *Changed columns* of
** docs/extern/bridge_abi.h.md. A model marks each column at an attach, at a
** toggle of the host, at a run of a system that writes it, and at a move.
*/
bool rules_filtered(rules_try_t *t)
{
    static filtered_t f;
    rules_rng_t r = { t->seed ^ 0xbf58476d1ce4e5b9ull };
    bool ok = true;

    for (uint32_t world = 0; ok && world < 8; world++) {
        f = (filtered_t){ .w = { .set = set, .wide = true }, .now = 1 };
        filtered_draw(&f, &r);
        ok = !plan_open(&f.w) && load(&f, false, t);
        for (uint32_t i = 0; ok && i < 96; i++)
            ok = step(&f, &r, t);
        for (uint32_t i = 0; !ok && i < f.plan.count; i++)
            printf("filtered: %s\n", f.plan.lines[i]);
        plan_close(&f.w);
    }
    return (ok);
}
