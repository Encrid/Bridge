/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static bool is_whole(rules_bytes_t delta, rules_bytes_t full, uint32_t id)
{
    uint64_t at[2];
    uint64_t part = rules_section(delta, id, &at[0]);
    uint64_t whole = rules_section(full, id, &at[1]);

    return (at[0] && at[1] && part == whole && !memcmp(delta.at + at[0],
        full.at + at[1], (size_t)(16 + part)));
}

static bool compare(rules_bytes_t *d, rules_bytes_t *f, rules_try_t *t,
    uint32_t step)
{
    uint64_t at;
    uint64_t len[2];

    for (uint32_t id = 0; id < RULES_SECTIONS; id++) {
        len[0] = rules_section(d[0], id, &at);
        len[1] = rules_section(d[1], id, &at);
        if (len[1] <= 2 * len[0] + RULES_SLACK || is_whole(d[0], f[0], id)
            || is_whole(d[1], f[1], id))
            continue;
        snprintf(t->why, sizeof(t->why), "step %u: section %u of the delta "
            "holds %llu bytes at %u entities, and %llu bytes at %u", step,
            id + 1, (unsigned long long)len[0], RULES_SMALL,
            (unsigned long long)len[1], RULES_LARGE);
        return (false);
    }
    return (true);
}

static bool step_both(rules_world_t *s, rules_try_t *t, uint32_t step)
{
    rules_rng_t r[2];
    rules_bytes_t d[2];
    rules_bytes_t f[2];
    uint32_t since[2];
    bool ok;

    r[0] = (rules_rng_t){ t->seed * 0x9e3779b97f4a7c15ull + step };
    r[1] = r[0];
    for (uint32_t i = 0; i < 2; i++) {
        since[i] = (uint32_t)bridge_read_tick(s[i].h.w);
        rules_advance(&s[i], &r[i], false);
        if (t->flag && !strcmp(t->flag, "each"))
            rules_step(&s[i], &r[i], true);
        d[i] = rules_take(s[i].h.w, since[i]);
        f[i] = rules_take(s[i].h.w, -1);
    }
    ok = compare(d, f, t, step);
    for (uint32_t i = 0; i < 2; i++) {
        free(d[i].at);
        free(f[i].at);
    }
    return (ok);
}

bool rules_size(rules_try_t *t)
{
    static rules_world_t s[2];
    bool ok = !rules_open(&s[0], t->seed, RULES_SMALL)
        && !rules_open(&s[1], t->seed, RULES_LARGE);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < RULES_STEPS; i++)
        ok = step_both(s, t, i);
    for (uint32_t i = 0; i < 2; i++)
        if (s[i].h.w)
            rules_close(&s[i], t);
    return (ok);
}
