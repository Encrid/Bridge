/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** A singleton holds 2 entities by its references. It is on no entity, so the
** holders of each of them have 1 id, which is 0: docs/extern/bridge_abi.h.md,
** *holders*.
*/
constexpr uint32_t ALONE_ENTITIES = 6;

static const char ME[] = "pa:one@0.1.0";

static plan_t make_plan(uint32_t seed)
{
    char line[2][PLAN_LINE];
    int at[2] = { 0, snprintf(line[1], PLAN_LINE, "c 0 3 ") };
    plan_t p = {};

    at[0] = snprintf(line[0], PLAN_LINE, "c 0 1 ");
    for (uint32_t i = 0; i < ALONE_ENTITIES; i++) {
        at[0] += snprintf(line[0] + at[0], PLAN_LINE - (size_t)at[0],
            "%s%u,0,0,0", i ? "," : "", PLAYED_SPAWN);
        at[1] += snprintf(line[1] + at[1], PLAN_LINE - (size_t)at[1],
            "%s%u,%u,0,0", i ? "," : "", PLAYED_HOLDERS, i + 1);
    }
    plan_add(&p, "t %u %u 24 8 pa:T0 { uint32_t a; bridge_ref_clear_t b[2]; }",
        1 + 128 * 5, BRIDGE_SINGLETON);
    plan_add(&p, "a 1 0");
    plan_add(&p, "%s", line[0]);
    plan_add(&p, "c 0 2 %u,0,0,%u", PLAYED_ATTACH, seed);
    plan_add(&p, "%s", line[1]);
    return (p);
}

/* The entities that the references name are heard with 1 holder of id 0. */
static bool judge(const plan_world_t *w, uint32_t *named, rules_try_t *t)
{
    uint64_t made[ALONE_ENTITIES] = {};
    uint64_t value[3] = {};
    uint32_t turn = 0;
    uint32_t heard = 0;
    uint32_t want;

    if (bridge_read_value(w->h.w, 0, plan_find_type(w->h.w, "pa:T0"),
        (bridge_buffer_t){ value, sizeof(value) }) != 1)
        return (kept_fail(t, "the singleton has no value"));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        if (!strcmp(k->text, "made") && turn < ALONE_ENTITIES)
            made[turn++] = (uint64_t)k->arg[0] << 32 | k->arg[1];
        if (strcmp(k->text, "holders") || heard >= turn)
            continue;
        want = made[heard] == value[1] || made[heard] == value[2];
        if (k->arg[0] != want || k->arg[1])
            return (kept_fail(t, "entity %u has %u holders of sum %u, and "
                "the singleton names it %u times", heard, k->arg[0],
                k->arg[1], want));
        *named += want;
        heard++;
    }
    return (heard == ALONE_ENTITIES || kept_fail(t, "%u reads of holders: %s",
        heard, plan_heard.error));
}

bool rules_kept_alone(uint32_t draw, rules_try_t *t)
{
    static uint32_t named;
    const plan_module_t m = { .identity = ME, .file = "planned" };
    const plan_t p = make_plan(1 + draw);
    plan_world_t w = { .wide = true, .roomy = true };
    bool ok;

    plan_forget();
    ok = !plan_open(&w) && !plan_load(&w, &p, &m);
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = !bridge_run_phase(w.h.w, "update");
    ok = (ok || kept_fail(t, "no world: %s", plan_heard.error))
        && judge(&w, &named, t);
    plan_close(&w);
    rules_need("an entity that a singleton holds", named);
    return (ok);
}
