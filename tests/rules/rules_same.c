/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static void run_steps(rules_world_t *s, uint64_t seed)
{
    rules_rng_t r;

    for (uint32_t i = 0; i < RULES_STEPS; i++) {
        r = (rules_rng_t){ seed * 0x9e3779b97f4a7c15ull + i };
        rules_advance(s, &r, 1);
    }
}

static rules_bytes_t run_one(rules_world_t *s, rules_try_t *t,
    uint64_t seed)
{
    rules_bytes_t now = {};

    if (rules_open(s, seed, RULES_SMALL))
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    else {
        run_steps(s, seed);
        now = rules_take(s->h.w, -1);
    }
    if (s->h.w)
        rules_close(s, t);
    return (now);
}

bool rules_determinism(rules_try_t *t)
{
    static rules_world_t s;
    uint64_t other = t->flag && !strcmp(t->flag, "other") ? 1 : 0;
    rules_bytes_t now[2] = { run_one(&s, t, t->seed), {} };
    bool ok = now[0].len > 0;

    if (ok)
        now[1] = run_one(&s, t, t->seed + other);
    ok = ok && now[1].len > 0;
    if (ok) {
        ok = rules_same(now[0], now[1], t, "2 runs of the seed");
        printf("determinism: seed %llu: hash %016llx\n",
            (unsigned long long)(t->seed + other),
            (unsigned long long)rules_hash(now[1]));
    }
    free(now[0].at);
    free(now[1].at);
    return (rules_took_all(t, ok, false));
}
