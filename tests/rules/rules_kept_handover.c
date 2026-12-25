/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept_handover.h"

static bool begin(handover_t *s, rules_rng_t *r, rules_try_t *t)
{
    s->given[HANDOVER_COUNT] = 2 + rules_below(r, 11);
    s->given[HANDOVER_FIRST] = 1;
    s->w.wide = true;
    return (!plan_open(&s->w) || kept_fail(t, "no world: %s",
        plan_heard.error));
}

static bool load(handover_t *s, bool reload, rules_try_t *t)
{
    return (!handover_load(s, reload) || kept_fail(t, "no %s: %s",
        reload ? "reload" : "load", plan_heard.error));
}

static bool check(handover_t *s, const char *when, rules_try_t *t)
{
    handover_learn(s, true);
    return (handover_judge(s, 0, when, t)
        && handover_judge_items(s, when, t) && handover_retake(s, when, t)
        && (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t,
        "the next phase failed: %s", plan_heard.error)));
}

/*
** The new instance clones in `reload`, on a backend that keeps the old one
** beside it. Then the `shutdown` of the old one destroys a part of the ids
** before its own, and gives a part of them a list. That changes no id of the
** new instance, which makes its copies at the barrier: *bridge_reload* in
** docs/extern/bridge.h.md. In 1 of 2 seeds a group of 2 modules does so, and
** each `shutdown` can name the ids of the other module too.
*/
bool rules_reclone(rules_try_t *t)
{
    static handover_t s;
    rules_rng_t r = { t->seed ^ 0xa0761d6478bd642full };
    bool ok;

    s = (handover_t){};
    ok = begin(&s, &r, t);
    s.given[HANDOVER_GROWN] = 1 + rules_below(&r, 4);
    s.given[HANDOVER_DOOMED] = rules_next(&r) & rules_next(&r) & 0xffffffff;
    s.given[HANDOVER_GIVEN] = rules_next(&r) & 0xffffffff;
    s.given[HANDOVER_AGAIN] = rules_below(&r,
        (uint32_t)s.given[HANDOVER_COUNT] + 1);
    s.given[HANDOVER_UNDONE] = rules_next(&r) & rules_next(&r) & 0xffffff;
    s.paired = t->seed % 2 == 0;
    ok = ok && load(&s, false, t) && load(&s, true, t)
        && check(&s, "the reload", t) && check(&s, "the next phase", t);
    plan_close(&s.w);
    return (ok);
}

/* The host destroys a copy that waits: it is dead after that barrier. */
static bool end_copy(handover_t *s, rules_rng_t *r, rules_try_t *t)
{
    uint32_t i = rules_below(r, HANDOVER_IDS);
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 0, nullptr };

    handover_learn(s, true);
    for (uint32_t n = 0; n < HANDOVER_IDS && !s->twin[i]; n++)
        i = (i + 1) % HANDOVER_IDS;
    e.id = s->ids[i];
    s->value[i] = 0;
    return (!bridge_write(s->w.h.w, "handover:handover@0.1.0", &e, 1)
        || kept_fail(t, "no destroy: %s", plan_heard.error));
}

/*
** The observer of a module clones, so its change waits for the next barrier.
** Then the host spawns as the module, also more ids than it has left. The
** image between the 2 is good, and the copies come: *bridge_spawn* there.
** Before that, the host can destroy one of them.
*/
bool rules_heard(rules_try_t *t)
{
    static handover_t s;
    rules_rng_t r = { t->seed ^ 0xe7037ed1a0b428dbull };
    uint64_t ids[HANDOVER_SPAWNS];
    bool ok;

    s = (handover_t){};
    ok = begin(&s, &r, t);
    s.given[HANDOVER_HEARD] = 1 + rules_below(&r,
        (uint32_t)s.given[HANDOVER_COUNT]);
    ok = ok && load(&s, false, t);
    for (uint32_t i = 0; ok && i < 3; i++) {
        ok = !bridge_spawn(s.w.h.w, "handover:handover@0.1.0", ids,
            1 + rules_below(&r, HANDOVER_SPAWNS)) || kept_fail(t,
            "no spawn: %s", plan_heard.error);
        ok = ok && handover_retake(&s, "the spawn", t);
    }
    ok = ok && (rules_below(&r, 2) || end_copy(&s, &r, t));
    ok = ok && (!bridge_run_phase(s.w.h.w, "update") || kept_fail(t,
        "no phase: %s", plan_heard.error)) && check(&s, "the phase", t);
    plan_close(&s.w);
    return (ok);
}
