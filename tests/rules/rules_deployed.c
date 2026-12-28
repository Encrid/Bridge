/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_deployed.h"

static uint32_t reached[2];
static uint32_t reaches;

/* Adds a text that the record of a refusal can have. */
void deployed_say(deployed_t *d, const char *format, ...)
{
    va_list args;

    if (d->count > DEPLOYED_FAULTS + 1)
        return;
    va_start(args, format);
    vsnprintf(d->says[d->count++], sizeof(d->says[0]), format, args);
    va_end(args);
}

/* Ranges with gaps of 0 or more ids between them, in any order. */
static void draw_ranges(deployed_t *d)
{
    static const char *const NAMES[DEPLOYED_RANGES] = { "a:b", nullptr,
        "few:few", "x:yy" };
    const uint32_t n = rules_below(&d->r, DEPLOYED_RANGES + 1);
    const uint32_t from = rules_below(&d->r, DEPLOYED_RANGES);
    uint32_t at = 1;

    for (uint32_t i = 0; i < n; i++) {
        bridge_range_t *g = &d->ranges[n < DEPLOYED_RANGES ? i
            : (i + from) % DEPLOYED_RANGES];

        at += rules_below(&d->r, 2) * rules_below(&d->r, 90);
        *g = (bridge_range_t){ NAMES[i], at, 1 + rules_below(&d->r, 70) };
        at += g->count;
    }
    d->h.cfg.ranges = n ? d->ranges : nullptr;
    d->h.cfg.range_count = n;
}

/* A good deployment, whose numbers are at their least 1 time in 3. */
static void draw_good(deployed_t *d)
{
    static const char *const PHASES[DEPLOYED_PHASES] = { "update", "p",
        "a phase" };
    static char longest[4 + 127 + 1] = "x:y:";
    bridge_config_t *c = &d->h.cfg;
    const bool least = rules_below(&d->r, 3) == 0;

    memset(longest + 4, 'z', 127);
    c->threads = 1 + rules_below(&d->r, 3);
    c->observer_passes = least ? 1 : 1 + rules_below(&d->r, 9);
    c->table_growth = least ? 100 : 100 + rules_below(&d->r, 200);
    c->table_hash_fill = least ? 1 : 1 + rules_below(&d->r, 99);
    c->table_retry = least ? 1 : 1 + rules_below(&d->r, 99);
    c->table_keep = least ? 1 : 1 + rules_below(&d->r, 9);
    c->failure_gap = least ? BRIDGE_NONE : 1 + (int32_t)rules_below(&d->r,
        99);
    c->profile = (enum bridge_flag)(1 + rules_below(&d->r, 2));
    c->validate = (enum bridge_flag)(1 + rules_below(&d->r, 2));
    c->track_changes = (enum bridge_flag)(1 + rules_below(&d->r, 2));
    c->phase_count = 1 + rules_below(&d->r, DEPLOYED_PHASES);
    memcpy(d->phase, PHASES, sizeof(PHASES));
    c->phases = d->phase;
    d->pairs[0] = (bridge_order_t){ "a:b:c", "a:b:d" };
    d->pairs[1] = (bridge_order_t){ "a:b:d",
        rules_below(&d->r, 2) ? longest : "x:y:z" };
    c->order_count = rules_below(&d->r, 3);
    c->order = c->order_count ? d->pairs : nullptr;
    if (rules_below(&d->r, 2)) {
        c->budget.sparse_sets = 1 + rules_below(&d->r, 9);
        c->budget.direct_indexed = 1 + rules_below(&d->r, 9);
        c->budget.references = 1 + rules_below(&d->r, 99);
        c->budget.heap = least ? 16 : 16 + (int64_t)rules_below(&d->r, 999);
        c->budget.messages = least ? BRIDGE_NONE : 1;
    }
    draw_ranges(d);
}

static void draw_faults(deployed_t *d)
{
    static uint32_t (*const TABLES[3])(const deployed_fault_fn_t **)
        = { deployed_key_faults, deployed_budget_faults,
        deployed_list_faults };
    const uint32_t n = rules_below(&d->r, 4);
    const deployed_fault_fn_t *faults;
    uint32_t table;
    uint32_t last = UINT32_MAX;
    uint32_t count;

    for (uint32_t i = 0; i < n && i < DEPLOYED_FAULTS; i++) {
        table = rules_below(&d->r, 3);
        if (table == last || (table == 2 && d->h.cfg.budget.entities
            > UINT32_MAX))
            continue;
        last = table;
        count = TABLES[table](&faults);
        faults[rules_below(&d->r, count)](d);
    }
}

static bool judge(deployed_t *d, rules_try_t *t)
{
    const char *phase = d->h.cfg.phase_count ? d->phase[0] : nullptr;
    bridge_world_t *w = bridge_create(&d->h.cfg, plan_hear, nullptr);
    bool said = false;
    int ran = 0;

    reached[d->count != 0]++;
    if (w) {
        if (!d->count)
            ran = bridge_run_phase(w, phase);
        (void)bridge_destroy(w);
    }
    for (uint32_t i = 0; i < d->count; i++)
        said = said || plan_said(d->says[i]);
    if ((w != nullptr) != !d->count || ran)
        return (kept_fail(t, "a deployment %s%s: %s", d->count
            ? "is taken in spite of: " : "with no fault is refused",
            d->count ? d->says[0] : "", plan_heard.error));
    if (d->count && plan_heard.count != 1)
        return (kept_fail(t, "a refusal is %u records, and it is 1",
            plan_heard.count));
    return (!d->count || said || kept_fail(t, "a refusal must say \"%s\" or "
        "\"%s\", and it says: %s", d->says[0], d->says[1],
        plan_heard.error));
}

/* A good deployment with no sink gives no world. */
static bool try_sinkless(rules_try_t *t)
{
    bridge_world_t *w;
    host_t h;

    host_init(&h);
    plan_forget();
    w = bridge_create(&h.cfg, nullptr, nullptr);
    if (!w)
        w = bridge_create(nullptr, plan_hear, nullptr);
    if (!w)
        return (!plan_heard.count || kept_fail(t, "a world with no sink or "
            "no config says %s", plan_heard.error));
    (void)bridge_destroy(w);
    return (kept_fail(t, "a world with no sink or no config is made"));
}

/*
** The libraries of the backends stay open, so no world of the part loads them
** again: macOS checks a library each time that it loads.
*/
bool rules_deployed(rules_try_t *t)
{
    void *const held[2] = { host_hold_library(BRIDGE_TESTS_ALL_PATH),
        host_hold_library(BRIDGE_TESTS_PATH) };
    static deployed_t d;
    const bool reaching = t->seed % 8 == 1;
    bool ok = try_sinkless(t) && (!reaching || deployed_reach(t));

    reaches += reaching;
    rules_need("a shared memory of 4 GiB", reaches);
    memset(reached, 0, sizeof(reached));
    for (uint32_t i = 0; ok && i < 24; i++) {
        d = (deployed_t){ .r = { t->seed * 0x9e3779b97f4a7c15ull + i } };
        host_init(&d.h);
        draw_good(&d);
        draw_faults(&d);
        if (t->flag && !strcmp(t->flag, "deaf"))
            d.count = 0;
        plan_forget();
        ok = judge(&d, t);
    }
    host_drop_library(held[0]);
    host_drop_library(held[1]);
    printf("deployed: seed %llu: %u worlds, %u refusals\n",
        (unsigned long long)t->seed, reached[0], reached[1]);
    return (ok);
}
