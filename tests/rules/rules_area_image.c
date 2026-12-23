/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

constexpr uint32_t SPOILS = 64;
constexpr uint32_t CHANGES = 13;

typedef struct {
    uint64_t refused;
    uint64_t applied;
} spoils_t;

static spoils_t counted;

static uint32_t change_word(uint32_t x, uint32_t k)
{
    static const uint32_t FIXED[8] = { 0, 1, 2, 3, 4, 8, 16, UINT32_MAX };

    if (k < 8u)
        return (FIXED[k]);
    if (k == 8u)
        return (x + 1u);
    if (k == 9u)
        return (x - 1u);
    if (k == 10u)
        return (x + 8u);
    if (k == 11u)
        return (x - 8u);
    return (x ^ 0x8000'0000u);
}

static uint32_t spoiled(uint32_t x, uint32_t k)
{
    uint32_t to = change_word(x, k);

    return (to == x ? x ^ 0x8000'0000u : to);
}

static bool same_sum(bridge_world_t *w, uint64_t sum, rules_try_t *t,
    const char *what)
{
    uint64_t now = 0;

    if (!bridge_checksum(w, &now) && now == sum)
        return (true);
    snprintf(t->why, sizeof(t->why), "the sum is not kept %s", what);
    return (false);
}

static bool try_apply(rules_world_t *s, rules_bytes_t good, uint8_t *copy,
    uint64_t sum, rules_try_t *t, bool forced)
{
    int got = bridge_apply_image(s->h.w, copy, (uint64_t)good.len);

    if (got == 1) {
        counted.refused += !forced;
        if (t->flag && !strcmp(t->flag, "frame"))
            rules_advance(s, &(rules_rng_t){ t->seed }, 1);
        return (same_sum(s->h.w, sum, t, "after a refusal"));
    }
    if (got != 0) {
        snprintf(t->why, sizeof(t->why), "the apply gave %d", got);
        return (false);
    }
    counted.applied++;
    if (bridge_apply_image(s->h.w, good.at, (uint64_t)good.len)) {
        snprintf(t->why, sizeof(t->why), "the good image is refused after "
            "a spoiled one was applied");
        return (false);
    }
    return (same_sum(s->h.w, sum, t, "after the good image again"));
}

static bool spoil_each(rules_world_t *s, rules_bytes_t good, uint64_t sum,
    rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x9e3779b97f4a7c15ull };
    uint8_t *copy = malloc((size_t)good.len);
    uint32_t at = 0;
    uint32_t x;
    uint32_t to;
    bool ok = copy != nullptr;

    for (uint32_t i = 0; ok && i < SPOILS; i++) {
        memcpy(copy, good.at, (size_t)good.len);
        at = i ? 4 * rules_below(&r, (uint32_t)(good.len / 4)) : 0;
        memcpy(&x, copy + at, 4);
        to = spoiled(x, i ? rules_below(&r, CHANGES) : CHANGES - 1);
        memcpy(copy + at, &to, 4);
        ok = try_apply(s, good, copy, sum, t, i == 0);
        if (!ok)
            snprintf(t->why + strlen(t->why), sizeof(t->why)
                - strlen(t->why), ", in spoil %u of the word at %u", i, at);
    }
    free(copy);
    return (ok);
}

/*
** A spoiled image is refused and the world keeps its sum, or it is applied
** and the good image then gives the sum again. Each seed spoils 64 words
** of the image of a generated world, each by 1 of 13 changes, and a change
** that keeps the word flips its top bit instead. The first spoil of each
** seed flips the top bit of the first word, so each seed reaches a
** refusal; the count of refused leaves it out. The counts are for the
** whole run.
*/
static bool image_spoil(rules_try_t *t)
{
    static rules_world_t s;
    rules_bytes_t good = {};
    uint64_t sum = 0;
    bool ok = !rules_open(&s, t->seed, RULES_SMALL);

    if (ok) {
        for (uint32_t i = 0; i < 3; i++)
            rules_advance(&s, &(rules_rng_t){ t->seed + i }, 1);
        good = rules_take(s.h.w, -1);
        if (good.len <= 16)
            snprintf(t->why, sizeof(t->why), "the image is %lld bytes",
                (long long)good.len);
        else if (bridge_checksum(s.h.w, &sum))
            snprintf(t->why, sizeof(t->why), "the checksum failed");
        ok = good.len > 16 && t->why[0] == 0
            && spoil_each(&s, good, sum, t);
    } else
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    if (s.h.w)
        rules_close(&s, t);
    free(good.at);
    printf("image-spoil: refused %llu, applied %llu\n",
        (unsigned long long)counted.refused,
        (unsigned long long)counted.applied);
    return (ok);
}

static const rules_entry_t RULES[] = {
    { "image-spoil", image_spoil }
};

uint32_t rules_area_image(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
