/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "region.h"
#include "region_rules.h"

/*
** Model rule: a seeded sequence of takes, gives and grows on a region with
** room for each gap keeps the gap list sorted, disjoint, not touching and
** below the used length, and its bytes are the free bytes of a byte model
** below the used length. A take or grow never gives a taken byte. The false
** variant leak marks a given block free in the model only by half.
*/

constexpr uint32_t LEN = 192;
constexpr uint32_t BLOCKS = 64;
constexpr int STEPS = 200;

typedef struct {
    uint64_t state;
} rng_t;

typedef struct {
    uint32_t at[BLOCKS];
    uint32_t len[BLOCKS];
    uint32_t count;
    unsigned char owned[LEN];
} model_t;

static uint32_t below(rng_t *g, uint32_t n)
{
    uint64_t x = g->state ? g->state : 0x9e3779b97f4a7c15ull;

    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    g->state = x;
    return (n ? (uint32_t)((x * 0x2545f4914f6cdd1dull) % n) : 0);
}

static int fail(uint64_t seed, int step, const char *why)
{
    printf("model: seed %llu: FAIL: step %d: %s\n",
        (unsigned long long)seed, step, why);
    return (1);
}

static int mark(model_t *m, uint32_t at, uint32_t len, unsigned char v)
{
    uint32_t i = at;

    while (i < at + len) {
        if (v && m->owned[i])
            return (1);
        m->owned[i++] = v;
    }
    return (0);
}

static const char *check(const region_t *r, const model_t *m)
{
    uint32_t i = 0;
    uint32_t b = 0;
    uint32_t in = 0;

    while (i < r->count) {
        if (!r->gaps[i].len)
            return ("a gap of no bytes");
        if (i && r->gaps[i - 1].at + r->gaps[i - 1].len >= r->gaps[i].at)
            return ("gaps not sorted, disjoint and apart");
        if (r->gaps[i].at + r->gaps[i].len > r->used)
            return ("a gap past the used length");
        i++;
    }
    if (r->count && r->gaps[r->count - 1].at + r->gaps[r->count - 1].len
        == r->used)
        return ("a gap touches the used length");
    while (b < LEN) {
        i = 0;
        in = 0;
        while (i < r->count && !in) {
            in = b >= r->gaps[i].at && b < r->gaps[i].at + r->gaps[i].len;
            i++;
        }
        if (b >= r->used && m->owned[b])
            return ("a taken byte past the used length");
        if (b < r->used && in == m->owned[b])
            return ("the gap bytes are not the free bytes");
        b++;
    }
    return (nullptr);
}

static void give(region_t *r, model_t *m, rng_t *g, bool leak)
{
    uint32_t k = below(g, m->count);
    uint32_t len = m->len[k];

    region_give(r, m->at[k], len);
    mark(m, m->at[k], leak && len > 1 ? len / 2 : len, 0);
    m->count--;
    m->at[k] = m->at[m->count];
    m->len[k] = m->len[m->count];
}

static int take(region_t *r, model_t *m, rng_t *g)
{
    uint32_t len = 1 + below(g, 24);
    uint32_t at = 0;

    if (m->count == BLOCKS || !region_take(r, len, &at))
        return (0);
    if (at + len > LEN || mark(m, at, len, 1))
        return (1);
    m->at[m->count] = at;
    m->len[m->count++] = len;
    return (0);
}

static int grow(region_t *r, model_t *m, rng_t *g)
{
    uint32_t k = below(g, m->count);
    uint32_t more = 1 + below(g, 8);

    if (!region_grow(r, m->at[k], m->len[k], m->len[k] + more))
        return (0);
    if (m->at[k] + m->len[k] + more > LEN
        || mark(m, m->at[k] + m->len[k], more, 1))
        return (1);
    m->len[k] += more;
    return (0);
}

static int run_seed(uint64_t seed, bool leak)
{
    region_t r = { .len = LEN };
    model_t m = {};
    rng_t g = { seed };
    const char *why = nullptr;
    int step = 0;
    uint32_t op = 0;
    int bad = 0;

    if (!region_make_room(&r, LEN))
        return (fail(seed, 0, "no room"));
    while (step < STEPS && !bad) {
        op = below(&g, 10);
        if (op < 5 || !m.count)
            bad = take(&r, &m, &g) ? fail(seed, step, "a take of taken bytes")
                : 0;
        else if (op < 9)
            give(&r, &m, &g, leak);
        else
            bad = grow(&r, &m, &g) ? fail(seed, step, "a grow over taken bytes")
                : 0;
        why = bad ? nullptr : check(&r, &m);
        if (why)
            bad = fail(seed, step, why);
        step++;
    }
    free(r.gaps);
    return (bad);
}

void region_rules(char **words, int count)
{
    uint64_t from = 1;
    uint64_t seeds = 8;
    uint64_t s = 0;
    unsigned failed = 0;
    bool leak = false;
    int i = 1;

    while (i < count) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            from = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "leak"))
            leak = true;
        i++;
    }
    while (s < seeds) {
        failed += (unsigned)run_seed(from + s, leak);
        s++;
    }
    printf("model: seeds %llu to %llu: %llu passed, %u failed\n",
        (unsigned long long)from, (unsigned long long)(from + seeds - 1),
        (unsigned long long)(seeds - failed), failed);
}
