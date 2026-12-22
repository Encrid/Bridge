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
    RULES_SMALL * 100, RULES_LARGE };

static const uint32_t INDEX = 2;
static const uint32_t ROWS = 4;
static const uint32_t SPACE = 7;
static const uint32_t BASE = 1;

typedef struct {
    rules_bytes_t was;
    rules_bytes_t d;
    rules_bytes_t now;
} rules_takes_t;

static bool is_flag(const rules_try_t *t, const char *flag)
{
    return (t->flag && !strcmp(t->flag, flag));
}

static uint64_t measure(const rules_takes_t *k, uint32_t id,
    const rules_try_t *t, uint32_t size)
{
    uint64_t at;
    uint64_t len = rules_section(k->d, id, &at);

    if (id == ROWS && is_flag(t, "whole"))
        len = rules_section(k->now, id, &at);
    if (id == ROWS && is_flag(t, "bitmap"))
        len += (size + 7u) / 8u;
    return (len);
}

static bool say(rules_try_t *t, const char *what, uint32_t k, uint64_t a,
    uint64_t b)
{
    snprintf(t->why, sizeof(t->why), "at %u entities, %s: %llu, at %u: "
        "%llu", SIZES[k], what, (unsigned long long)a, SIZES[BASE],
        (unsigned long long)b);
    return (false);
}

static bool check_index(const rules_takes_t *k, rules_try_t *t, uint32_t i)
{
    rules_index_t x;

    if (!rules_read_index(k->d, &x))
        return (say(t, "the index goes whole or cannot be read, pages",
            i, x.count, 0));
    if (is_flag(t, "pagebits"))
        x.rest += (SIZES[i] + 7u) / 8u;
    if (x.rest)
        return (say(t, "the index holds bytes past its pages", i, x.rest,
            0));
    for (uint32_t p = 0; p < x.count; p++)
        if (!rules_page_changed(k->was, k->now, x.pages[p]))
            return (say(t, "the index holds a page with no change", i,
                x.pages[p], x.count));
    return (true);
}

static bool check_space(const rules_takes_t *k, rules_try_t *t, uint32_t i)
{
    rules_space_t x[2];

    if (!rules_read_space(k[BASE].d, &x[0]) || !rules_read_space(k[i].d,
        &x[1]))
        return (say(t, "the space section cannot be read", i, 0, 0));
    if (is_flag(t, "space")) {
        x[1].entries += SIZES[i] / 64u;
        x[1].rest += 32ull * (SIZES[i] / 64u);
    }
    if (x[1].gaps > RULES_GAPS)
        return (say(t, "the gaps of the regions", i, x[1].gaps, x[0].gaps));
    if (x[1].entries != x[0].entries)
        return (say(t, "the entries of the heap", i, x[1].entries,
            x[0].entries));
    if (x[1].rest != x[0].rest)
        return (say(t, "the space bytes past the gaps", i, x[1].rest,
            x[0].rest));
    return (true);
}

static bool compare(const rules_takes_t *k, rules_try_t *t)
{
    uint64_t len[RULES_SIZES] = {};

    for (uint32_t i = 0; i < t->sizes; i++)
        if (rules_count_sections(is_flag(t, "offset") ? (rules_bytes_t){
            k[i].d.at + 8, k[i].d.len - 8 } : k[i].d) != RULES_SECTIONS)
            return (say(t, "sections", i, 0, RULES_SECTIONS));
    for (uint32_t i = BASE + 1; i < t->sizes; i++)
        if (!check_index(&k[i], t, i) || !check_space(k, t, i))
            return (false);
    for (uint32_t id = 0; id < RULES_SECTIONS; id++) {
        for (uint32_t i = 0; i < t->sizes; i++)
            len[i] = measure(&k[i], id, t, SIZES[i]);
        for (uint32_t i = BASE + 1; i < t->sizes; i++)
            if (id != INDEX && id != SPACE && len[i] > len[BASE])
                return (snprintf(t->why, sizeof(t->why), "section %u of the "
                    "delta holds %llu, %llu, %llu and %llu bytes at 50, 500, "
                    "5000 and 50000 (0: not run) entities", id + 1,
                    (unsigned long long)len[0], (unsigned long long)len[1],
                    (unsigned long long)len[2], (unsigned long long)len[3])
                    < 0);
    }
    return (true);
}

static bool step_all(rules_world_t *s, rules_try_t *t, uint32_t step)
{
    rules_rng_t r;
    rules_takes_t k[RULES_SIZES];
    uint32_t since;
    uint32_t changes = s[0].changes;
    bool ok;

    for (uint32_t i = 0; i < t->sizes; i++) {
        r = (rules_rng_t){ t->seed * 0x9e3779b97f4a7c15ull + step };
        since = (uint32_t)bridge_read_tick(s[i].h.w);
        k[i].was = rules_take(s[i].h.w, -1);
        rules_advance(&s[i], &r, -1);
        if (is_flag(t, "each"))
            rules_step(&s[i], &r, true);
        k[i].d = rules_take(s[i].h.w, since);
        k[i].now = rules_take(s[i].h.w, -1);
    }
    ok = compare(k, t);
    for (uint32_t i = 0; i < t->sizes; i++) {
        free(k[i].was.at);
        free(k[i].d.at);
        free(k[i].now.at);
    }
    if (!ok)
        snprintf(t->why + strlen(t->why), sizeof(t->why) - strlen(t->why),
            ", at step %u, for %u index changes", step,
            s[0].changes - changes);
    return (ok);
}

bool rules_size(rules_try_t *t)
{
    static rules_world_t s[RULES_SIZES];
    bool ok = true;

    for (uint32_t k = 0; ok && k < t->sizes; k++)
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
