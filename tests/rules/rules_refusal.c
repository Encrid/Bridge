/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static const char *const HOW[4] = { "a flipped byte", "a cut length",
    "2 swapped sections", "a word overwritten" };

static void swap(rules_bytes_t b, rules_rng_t *r)
{
    uint64_t at[2];
    uint64_t len[2];
    uint32_t id = rules_below(r, RULES_SECTIONS - 1);
    uint8_t *keep;

    len[0] = rules_section(b, id, &at[0]);
    len[1] = rules_section(b, id + 1, &at[1]);
    len[0] = 16 + len[0] + (8u - len[0] % 8u) % 8u;
    len[1] = 16 + len[1] + (8u - len[1] % 8u) % 8u;
    keep = at[0] && at[1] ? malloc((size_t)len[0]) : nullptr;
    if (!keep)
        return;
    memcpy(keep, b.at + at[0], (size_t)len[0]);
    memmove(b.at + at[0], b.at + at[1], (size_t)len[1]);
    memcpy(b.at + at[0] + len[1], keep, (size_t)len[0]);
    free(keep);
}

static rules_bytes_t spoil(rules_bytes_t good, rules_rng_t *r, uint32_t how)
{
    rules_bytes_t b = { malloc((size_t)good.len), good.len };
    uint64_t at = rules_below(r, (uint32_t)good.len);
    uint64_t word = rules_next(r);
    rules_bytes_t g;

    if (!b.at)
        return (b);
    memcpy(b.at, good.at, (size_t)good.len);
    if (how == 0)
        b.at[at] ^= (uint8_t)(1 + rules_below(r, 255));
    if (how == 1)
        b.len = (int64_t)at;
    if (how == 2)
        swap(b, r);
    if (how == 3 && at / 8 * 8 + 8 <= (uint64_t)b.len)
        memcpy(b.at + at / 8 * 8, &word, 8);
    g = rules_guard(b.at, b.len);
    free(b.at);
    return (g);
}

static bool judge_refused(rules_world_t *s, rules_bytes_t before,
    rules_try_t *t)
{
    rules_bytes_t after;
    bool ok;

    t->refused++;
    if (t->flag && !strcmp(t->flag, "tick"))
        (void)bridge_write(s[1].h.w, "shown:shown@0.1.0", nullptr, 0);
    after = rules_take(s[1].h.w, -1);
    ok = rules_same(before, after, t, "after a refusal");
    free(after.at);
    if (ok && !rules_last_say()[0]) {
        snprintf(t->why, sizeof(t->why), "refused with no message");
        ok = false;
    }
    return (ok);
}

static bool judge(rules_world_t *s, rules_bytes_t bad, rules_try_t *t)
{
    rules_bytes_t now[2];
    int got;
    bool ok;

    now[1] = rules_take(s[1].h.w, -1);
    rules_forget();
    got = bridge_apply_image(s[1].h.w, bad.at, (uint64_t)bad.len);
    if (got == 1) {
        ok = judge_refused(s, now[1], t);
        free(now[1].at);
        return (ok);
    }
    free(now[1].at);
    now[0] = rules_take(s[0].h.w, -1);
    now[1] = rules_take(s[1].h.w, -1);
    ok = got == 0 && rules_same(now[0], now[1], t, "a merge");
    if (got != 0 && got != 1)
        snprintf(t->why, sizeof(t->why), "the apply gave %d", got);
    t->merged += got == 0;
    free(now[0].at);
    free(now[1].at);
    return (ok);
}

static bool try_all(rules_world_t *s, rules_bytes_t base, rules_bytes_t good,
    rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0xc2b2ae3d27d4eb4full };
    uint32_t how;
    rules_bytes_t bad;
    bool ok = true;

    for (uint32_t i = 0; ok && i < RULES_TRIALS; i++) {
        how = rules_below(&r, 4);
        ok = rules_join(&s[1], base, t);
        bad = spoil(good, &r, how);
        if (ok && !bad.at)
            snprintf(t->why, sizeof(t->why), "no room for the spoiled copy");
        ok = ok && bad.at && judge(s, bad, t);
        rules_unguard(bad);
        if (!ok)
            snprintf(t->why + strlen(t->why), sizeof(t->why)
                - strlen(t->why), ", in trial %u of %s", i, HOW[how]);
    }
    return (ok);
}

bool rules_refusal(rules_try_t *t)
{
    static rules_world_t s[2];
    bool full = t->flag && !strcmp(t->flag, "full");
    rules_bytes_t base = {};
    rules_bytes_t good = {};
    bool ok = !rules_open(&s[0], t->seed, RULES_SMALL)
        && !rules_open(&s[1], t->seed, RULES_SMALL);

    if (ok) {
        base = rules_take(s[0].h.w, -1);
        for (uint32_t i = 0; i < RULES_STEPS; i++)
            rules_advance(&s[0], &(rules_rng_t){ t->seed + i }, true);
        good = rules_take(s[0].h.w, full ? -1 : (int64_t)s[0].since);
        ok = good.len > 16 && try_all(s, base, good, t);
    } else
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; i < 2; i++)
        if (s[i].h.w)
            rules_close(&s[i], t);
    free(base.at);
    free(good.at);
    return (ok);
}
