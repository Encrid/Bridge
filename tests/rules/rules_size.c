/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static const uint32_t SIZES[RULES_SIZES] = { RULES_SMALL, RULES_SMALL * 10,
    RULES_LARGE };

static const uint64_t PAGE = 792;
static const uint32_t INDEX = 2;
static const uint32_t ROWS = 4;
static const uint32_t SPACE = 7;

static bool is_flag(const rules_try_t *t, const char *flag)
{
    return (t->flag && !strcmp(t->flag, flag));
}

static uint64_t measure(rules_bytes_t d, rules_bytes_t f, uint32_t id,
    const rules_try_t *t)
{
    uint64_t at;
    uint64_t len = rules_section(d, id, &at);

    if (id == ROWS && is_flag(t, "whole"))
        len = rules_section(f, id, &at);
    return (len);
}

static uint64_t grow(uint32_t id, const rules_try_t *t, uint32_t size)
{
    if (id == ROWS && is_flag(t, "bitmap"))
        return ((size + 7u) / 8u);
    if (id == SPACE && is_flag(t, "space"))
        return (size / 64u * 16u);
    return (0);
}

static bool count_all(const rules_bytes_t *d, rules_try_t *t)
{
    rules_bytes_t b;
    uint32_t found;

    for (uint32_t k = 0; k < RULES_SIZES; k++) {
        b = d[k];
        if (is_flag(t, "offset"))
            b = (rules_bytes_t){ b.at + 8, b.len - 8 };
        found = rules_count_sections(b);
        if (found != RULES_SECTIONS) {
            snprintf(t->why, sizeof(t->why), "the delta at %u entities "
                "holds %u sections", SIZES[k], found);
            return (false);
        }
    }
    return (true);
}

static bool compare(const rules_bytes_t *d, const rules_bytes_t *f,
    rules_try_t *t, uint32_t edits)
{
    uint64_t len[RULES_SIZES];

    if (!count_all(d, t))
        return (false);
    for (uint32_t id = 0; id < RULES_SECTIONS; id++) {
        for (uint32_t k = 0; k < RULES_SIZES; k++)
            len[k] = measure(d[k], f[k], id, t) + grow(id, t, SIZES[k]);
        if (len[2] <= len[1] + (id == INDEX ? PAGE * edits : 0)
            + (id == SPACE ? len[1] : 0))
            continue;
        snprintf(t->why, sizeof(t->why), "section %u of the delta holds "
            "%llu, %llu and %llu bytes at %u, %u and %u entities, for %u "
            "edits", id + 1, (unsigned long long)len[0],
            (unsigned long long)len[1], (unsigned long long)len[2],
            SIZES[0], SIZES[1], SIZES[2], edits);
        return (false);
    }
    return (true);
}

static bool step_all(rules_world_t *s, rules_try_t *t, uint32_t step)
{
    rules_rng_t r[RULES_SIZES];
    rules_bytes_t d[RULES_SIZES];
    rules_bytes_t f[RULES_SIZES];
    uint32_t since;
    uint32_t edits = s[0].edits;
    bool ok;

    for (uint32_t k = 0; k < RULES_SIZES; k++) {
        r[k] = (rules_rng_t){ t->seed * 0x9e3779b97f4a7c15ull + step };
        since = (uint32_t)bridge_read_tick(s[k].h.w);
        rules_advance(&s[k], &r[k], false);
        if (t->flag && !strcmp(t->flag, "each"))
            rules_step(&s[k], &r[k], true);
        d[k] = rules_take(s[k].h.w, since);
        f[k] = rules_take(s[k].h.w, -1);
    }
    ok = compare(d, f, t, s[0].edits - edits);
    for (uint32_t k = 0; k < RULES_SIZES; k++) {
        free(d[k].at);
        free(f[k].at);
    }
    if (!ok)
        snprintf(t->why + strlen(t->why), sizeof(t->why) - strlen(t->why),
            ", at step %u", step);
    return (ok);
}

bool rules_size(rules_try_t *t)
{
    static rules_world_t s[RULES_SIZES];
    bool ok = true;

    for (uint32_t k = 0; ok && k < RULES_SIZES; k++)
        ok = !rules_open(&s[k], t->seed, SIZES[k]);
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < RULES_STEPS; i++)
        ok = step_all(s, t, i);
    for (uint32_t k = 0; k < RULES_SIZES; k++)
        if (s[k].h.w)
            rules_close(&s[k], t);
    return (ok);
}
