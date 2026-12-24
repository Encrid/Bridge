/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept_doom.h"

/* Each entity that lost T0 is told once. */
static bool judge_told(const doom_t *s, uint32_t e, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    const uint32_t want = s->has[e][0] && s->state[e] != DOOM_ALIVE;
    uint32_t times = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        times += !strcmp(k[i].text, "told a")
            && k[i].arg[1] == (uint32_t)s->ids[e];
    return (times == want || kept_fail(t, "entity %u is told %u times, and "
        "the rule tells it %u times", e, times, want));
}

/* A field of clear that names a dead entity is 0, and each other stays. */
static bool judge_value(const doom_t *s, uint32_t e, uint32_t k,
    rules_try_t *t)
{
    const bool has = s->has[e][k] && s->state[e] != DOOM_DEAD
        && (k || s->state[e] == DOOM_ALIVE);
    uint64_t now[2] = {};
    uint64_t want;
    uint32_t name;
    int got = bridge_read_value(s->w.h.w, s->ids[e], s->types[k],
        (bridge_buffer_t){ now, sizeof(now) });

    if ((got == 1) != has)
        return (kept_fail(t, "entity %u, type %u: the read gave %d, and the "
            "rule says %u", e, k, got, has));
    for (uint32_t f = 0; has && f < 2; f++) {
        name = s->names[e][k][f];
        want = name ? s->ids[name - 1] : 0;
        want = !f && name && s->state[name - 1] == DOOM_DEAD ? 0 : want;
        if (now[f] != want)
            return (kept_fail(t, "entity %u, type %u, field %u names %u, and "
                "the rule says %u", e, k, f, (uint32_t)now[f],
                (uint32_t)want));
    }
    return (true);
}

bool doom_judge(const doom_t *s, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t e = 0; ok && e < DOOM_ENTITIES; e++)
        ok = judge_told(s, e, t) && judge_value(s, e, 0, t)
            && judge_value(s, e, 1, t);
    return (ok);
}
