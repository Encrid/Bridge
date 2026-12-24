/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/* The bits of doomed count from the last copy, as the module does. */
typedef struct {
    plan_world_t w;
    uint32_t count;
    uint32_t doomed;
    uint32_t first;
} reclone_t;

static void state(const reclone_t *s, bridge_artifact_t *a,
    bridge_setting_t *given)
{
    given[0] = (bridge_setting_t){ "count", BRIDGE_INT, {},
        { .i = s->count } };
    given[1] = (bridge_setting_t){ "doomed", BRIDGE_INT, {},
        { .i = s->doomed } };
    given[2] = (bridge_setting_t){ "first", BRIDGE_INT, {},
        { .i = s->first } };
    host_state_guarded(a, "cloner:cloner@0.1.0", "cloner");
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.spawns = 64;
    a->cfg.settings = given;
    a->cfg.setting_count = 3;
}

/* A copy whose new id the old instance destroyed is gone, and no other. */
static bool judge(const reclone_t *s, rules_try_t *t)
{
    const uint32_t type = plan_find_type(s->w.h.w, "cloner:Num");
    const plan_record_t *k = plan_heard.r;
    uint32_t said = 0;
    uint32_t value;
    bool gone;
    int got;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "clone"))
            continue;
        said++;
        value = 0;
        gone = s->doomed >> (s->count - 1 - k[i].arg[0]) & 1;
        got = bridge_read_value(s->w.h.w, KEPT_FIRST | k[i].arg[1], type,
            (bridge_buffer_t){ &value, sizeof(value) });
        if (gone ? got == 1 : got != 1 || value != k[i].arg[0] + 1)
            return (kept_fail(t, "%u copies, the mask %x destroyed: copy %u "
                "gave %d and holds %u", s->count, s->doomed, k[i].arg[0],
                got, value));
    }
    return (said == s->count || kept_fail(t, "%u sources gave %u new ids: %s",
        s->count, said, plan_heard.error));
}

static bool run(reclone_t *s, rules_try_t *t)
{
    bridge_setting_t given[3];
    bridge_artifact_t a;

    if (plan_open(&s->w))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    state(s, &a, given);
    if (bridge_load(s->w.h.w, &a))
        return (kept_fail(t, "no load: %s", plan_heard.error));
    plan_forget();
    if (bridge_reload(s->w.h.w, &a, 1))
        return (kept_fail(t, "no reload: %s", plan_heard.error));
    return (judge(s, t) && (!bridge_run_phase(s->w.h.w, "update")
        || kept_fail(t, "the next phase failed: %s", plan_heard.error)));
}

/*
** The reload function of a module clones, on a backend that keeps the old
** instance beside the new one. The shutdown of the old one destroys a part
** of the new ids before the barrier that makes the copies: *bridge_reload*
** in docs/extern/bridge.h.md.
*/
bool rules_reclone(rules_try_t *t)
{
    static reclone_t s;
    rules_rng_t r = { t->seed ^ 0xa0761d6478bd642full };
    bool ok;

    s = (reclone_t){ .count = 2 + rules_below(&r, 15), .first = 1 };
    s.doomed = 1 + rules_below(&r, (1u << s.count) - 1);
    ok = run(&s, t);
    plan_close(&s.w);
    return (ok);
}
