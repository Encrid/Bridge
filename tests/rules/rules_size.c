/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_size.h"

static const uint32_t SIZES[RULES_SIZES] = { RULES_SMALL, RULES_SMALL * 10,
    RULES_SMALL * 100, RULES_LARGE };

static const uint32_t INDEX = 2;
static const uint32_t ROWS = 4;
static const uint32_t SPACE = 7;
static const uint32_t MODULES = 8;
static const uint32_t BASE = 1;

typedef struct {
    rules_bytes_t was;
    rules_bytes_t d;
    rules_bytes_t now;
    uint32_t size;
    uint32_t step;
} rules_takes_t;

typedef struct {
    uint64_t len[RULES_STEPS][RULES_SECTIONS];
    rules_space_t space[RULES_STEPS];
} rules_run_t;

static bool is_flag(const rules_try_t *t, const char *flag)
{
    return (t->flag && !strcmp(t->flag, flag));
}

static bool say(rules_try_t *t, const char *what, uint32_t k, uint64_t a,
    uint64_t b)
{
    snprintf(t->why, sizeof(t->why), "at %u entities, %s: %llu, at %u: "
        "%llu", SIZES[k], what, (unsigned long long)a, SIZES[BASE],
        (unsigned long long)b);
    return (false);
}

static bool check_index(const rules_takes_t *k, rules_try_t *t)
{
    rules_index_t x;

    if (!rules_read_index(k->d, &x))
        return (say(t, "the index goes whole or cannot be read, pages",
            k->size, x.count, 0));
    if (is_flag(t, "pagebits"))
        x.rest += (SIZES[k->size] + 7u) / 8u;
    if (x.rest)
        return (say(t, "the index holds bytes past its pages", k->size,
            x.rest, 0));
    for (uint32_t p = 0; p < x.count; p++)
        if (!rules_page_changed(k->was, k->now, x.pages[p]))
            return (say(t, "the index holds a page with no change",
                k->size, x.pages[p], x.count));
    return (true);
}

/* A row or a cell with no change is in no delta, also in a small world. */
static bool check_changed(const rules_takes_t *k, rules_try_t *t)
{
    const rules_bytes_t b[3] = { is_flag(t, "older") ? k->now : k->was, k->d,
        k->now };
    char why[256];

    if (size_check_rows(b, why, sizeof(why))
        && size_check_cells(b, why, sizeof(why)))
        return (true);
    snprintf(t->why, sizeof(t->why), "at %u entities, the delta holds more "
        "than what changed: %s", SIZES[k->size], why);
    return (false);
}

static bool record(const rules_takes_t *k, rules_try_t *t, rules_run_t *run)
{
    rules_bytes_t b = k->d;
    uint64_t at;
    uint64_t *len = run->len[k->step];
    rules_space_t *space = &run->space[k->step];
    uint32_t n = SIZES[k->size];

    if (is_flag(t, "offset"))
        b = (rules_bytes_t){ b.at + 8, b.len - 8 };
    if (rules_count_sections(b) != RULES_SECTIONS)
        return (say(t, "sections", k->size, rules_count_sections(b),
            RULES_SECTIONS));
    if (!check_changed(k, t))
        return (false);
    if (k->size > BASE && !check_index(k, t))
        return (false);
    for (uint32_t id = 0; id < RULES_SECTIONS; id++)
        len[id] = rules_section(id == ROWS && is_flag(t, "whole") ? k->now
            : k->d, id, &at) + (id == ROWS && is_flag(t, "bitmap")
            ? (n + 7u) / 8u : 0u);
    if (!rules_read_space(k->d, space))
        return (say(t, "the space section cannot be read", k->size, 0, 0));
    if (is_flag(t, "space")) {
        space->entries += n / 64u;
        space->rest += 32ull * (n / 64u);
    }
    return (true);
}

/*
** Before step 1, half of the worlds take their own image, as a peer does. The
** delta after it holds each id of a module again, and nothing else.
*/
static bool is_applied(const rules_try_t *t, uint32_t step)
{
    return (step == 1 && t->seed % 2 == 0);
}

static bool apply_own(const rules_world_t *s, const rules_takes_t *k,
    rules_try_t *t)
{
    rules_bytes_t b = {};
    bool ok = true;

    if (!is_applied(t, k->step))
        return (true);
    b = rules_take(s->h.w, -1);
    ok = b.len > 0 && !bridge_apply_image(s->h.w, b.at, (uint64_t)b.len);
    free(b.at);
    if (!ok)
        snprintf(t->why, sizeof(t->why), "the world does not take its own "
            "image: %s", rules_last_say());
    return (ok);
}

static bool run_size(rules_world_t *s, rules_try_t *t, uint32_t i,
    rules_run_t *run)
{
    rules_rng_t r;
    rules_takes_t k = { .size = i };
    uint32_t since;
    uint32_t changes = 0;
    bool ok = !rules_open(s, t->seed, SIZES[i]);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (k.step = 0; ok && k.step < RULES_STEPS; k.step++) {
        r = (rules_rng_t){ t->seed * 0x9e3779b97f4a7c15ull + k.step };
        changes = s->changes;
        ok = apply_own(s, &k, t);
        since = (uint32_t)bridge_read_tick(s->h.w);
        k.was = rules_take(s->h.w, -1);
        rules_advance(s, &r, -1);
        if (is_flag(t, "each"))
            rules_step(s, &r, true);
        k.d = rules_take(s->h.w, since);
        k.now = rules_take(s->h.w, -1);
        ok = ok && record(&k, t, run);
        free(k.was.at);
        free(k.d.at);
        free(k.now.at);
    }
    if (!ok && k.step > 0)
        snprintf(t->why + strlen(t->why), sizeof(t->why) - strlen(t->why),
            ", at step %u, for %u index changes", k.step - 1,
            s->changes - changes);
    if (s->h.w)
        rules_close(s, t);
    return (ok);
}

static bool compare_step(const rules_run_t *run, rules_try_t *t,
    uint32_t step)
{
    const rules_space_t *b = &run[BASE].space[step];
    const rules_space_t *x;

    for (uint32_t i = BASE + 1; i < t->sizes; i++) {
        x = &run[i].space[step];
        if (x->gaps > RULES_GAPS)
            return (say(t, "the gaps of the regions", i, x->gaps, b->gaps));
        if (x->entries != b->entries)
            return (say(t, "the entries of the heap", i, x->entries,
                b->entries));
        if (x->rest != b->rest)
            return (say(t, "the space bytes past the gaps", i, x->rest,
                b->rest));
        for (uint32_t id = 0; id < RULES_SECTIONS; id++)
            if (id != INDEX && id != SPACE
                && !(id == MODULES && is_applied(t, step))
                && run[i].len[step][id] > run[BASE].len[step][id])
                return (snprintf(t->why, sizeof(t->why), "section %u of "
                    "the delta holds %llu, %llu and %llu bytes at 50, 500 "
                    "and %u entities", id + 1,
                    (unsigned long long)run[0].len[step][id],
                    (unsigned long long)run[BASE].len[step][id],
                    (unsigned long long)run[i].len[step][id], SIZES[i]) < 0);
    }
    return (true);
}

bool rules_size(rules_try_t *t)
{
    static rules_world_t s;
    static rules_run_t run[RULES_SIZES];
    bool ok = true;

    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    for (uint32_t i = 0; ok && i < t->sizes; i++)
        ok = run_size(&s, t, i, &run[i]);
    for (uint32_t step = 0; ok && step < RULES_STEPS; step++)
        if (!compare_step(run, t, step)) {
            snprintf(t->why + strlen(t->why), sizeof(t->why)
                - strlen(t->why), ", at step %u", step);
            ok = false;
        }
    return (rules_took_all(t, ok, false));
}
