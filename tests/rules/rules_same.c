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
        rules_advance(s, &r, true);
    }
}

bool rules_determinism(rules_try_t *t)
{
    static rules_world_t s[2];
    uint64_t other = t->flag && !strcmp(t->flag, "other") ? 1 : 0;
    rules_bytes_t now[2] = {};
    bool ok = !rules_open(&s[0], t->seed, RULES_SMALL)
        && !rules_open(&s[1], t->seed + other, RULES_SMALL);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    if (ok) {
        run_steps(&s[0], t->seed);
        run_steps(&s[1], t->seed + other);
        now[0] = rules_take(s[0].h.w, -1);
        now[1] = rules_take(s[1].h.w, -1);
        ok = rules_same(now[0], now[1], t, "2 runs of the seed");
        printf("determinism: seed %llu: hash %016llx\n",
            (unsigned long long)t->seed,
            (unsigned long long)rules_hash(now[1]));
    }
    for (uint32_t i = 0; i < 2; i++)
        if (s[i].h.w)
            rules_close(&s[i], t);
    free(now[0].at);
    free(now[1].at);
    return (ok);
}
