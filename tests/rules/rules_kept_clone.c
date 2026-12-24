/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

static bool load(plan_world_t *w, uint32_t count)
{
    const bridge_setting_t given = { "count", BRIDGE_INT, {}, { .i = count } };
    bridge_artifact_t a;

    host_state_plain(&a, "cloner:cloner@0.1.0", nullptr);
    host_name_module(&a, "cloner");
    a.cfg.spawns = 64;
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    return (!bridge_load(w->h.w, &a));
}

/* Entity i of the sources holds i + 1, and so does the copy i. */
static bool judge(plan_world_t *w, uint32_t count, uint32_t run,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(w->h.w, "cloner:Num");
    const plan_record_t *k = plan_heard.r;
    uint32_t value;
    uint32_t said = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "clone"))
            continue;
        said++;
        value = 0;
        if (bridge_read_value(w->h.w, KEPT_FIRST | k[i].arg[1], type,
            (bridge_buffer_t){ &value, sizeof(value) }) != 1
            || value != k[i].arg[0] + 1)
            return (kept_fail(t, "%u sources, the new ids at %d ids after "
                "them: copy %u holds %u", count, (int)run - (int)count,
                k[i].arg[0], value));
    }
    return (said == count || kept_fail(t, "%u sources gave %u new ids: %s",
        count, said, plan_heard.error));
}

/*
** Each new entity of a clone copies the entity at its own place in the list
** of the sources, wherever the list of the new ids is in the scratch arena:
** docs/extern/bridge_abi.h.md, *clone*.
*/
bool rules_clone(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
    const uint32_t count = 2 + rules_below(&r, 15);
    bool ok;

    w = (plan_world_t){};
    ok = (!plan_open(&w) && load(&w, count)) || kept_fail(t, "no world: %s",
        plan_heard.error);
    for (uint32_t run = 0; ok && run <= 2 * count; run++) {
        plan_forget();
        ok = (!bridge_run_phase(w.h.w, "update") && judge(&w, count, run, t))
            || kept_fail(t, "the phase failed: %s", plan_heard.error);
    }
    plan_close(&w);
    return (ok);
}
