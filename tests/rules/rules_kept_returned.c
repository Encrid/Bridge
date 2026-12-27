/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept.h"

/*
** The init of a module fails, so the world takes back the ids that it
** reserved for it. The ids before them end just under a multiple of 64, and
** these go beyond it. A peer that takes what changed is the same.
** The index of a delta holds the pages of 64 entries with a change, and no
** other page. It comes whole only if these pages are not shorter:
** docs/extern/bridge.h.md, *bridge_take_delta*.
*/
constexpr uint32_t RETURNED_PAGE = 64;
constexpr uint32_t RETURNED_UNDER = 32;
constexpr uint32_t RETURNED_PAGES = 7;
constexpr uint32_t RETURNED_TRIES = 5;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";

typedef struct {
    bridge_range_t range;
    uint32_t pages;
    uint32_t last;
    uint32_t changed;
} paged_t;

static void set_paged(host_t *h, void *ud)
{
    const paged_t *s = ud;

    h->cfg.ranges = &s->range;
    h->cfg.range_count = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
}

/* The bytes of so many entries of an index, with their 2 lists of bits. */
static uint64_t get_len(uint64_t entries)
{
    return ((12 * entries + 7) / 8 * 8 + (entries + 63) / 64 * 16);
}

static bool judge_pages(const paged_t *s, rules_bytes_t delta,
    rules_try_t *t)
{
    static uint32_t parted;
    static uint32_t whole;
    static uint32_t close;
    const uint64_t most = get_len((s->pages - 1ull) * RETURNED_PAGE
        + s->last);
    rules_index_t x = {};
    const bool parts = rules_read_index(delta, &x);
    uint64_t len = 0;
    uint32_t at = 0;
    uint32_t n = 0;

    for (uint32_t p = 0; p < s->pages; p++) {
        if (!(s->changed >> p & 1))
            continue;
        len += 8 + get_len(p + 1 < s->pages ? RETURNED_PAGE : s->last);
        at += parts && at < x.count && x.pages[at] == p;
        n++;
    }
    parted += len < most;
    whole += len >= most;
    close += len < most && n + 1 == s->pages;
    rules_need("an index in pages", parted);
    rules_need("an index that comes whole", whole);
    rules_need("an index in all its pages but 1", close);
    return ((len < most ? parts && at == n && x.count == n && !x.rest
        : !parts && x.whole) || kept_fail(t, "%u pages, the last of %u "
        "entries, changed %x: %u pages come, %u as they must, whole %u",
        s->pages, s->last, s->changed, x.count, at, x.whole));
}

/* The host places 1 entity in each page that changes. */
static bool try_pages(paged_t *s, rules_rng_t *r, rules_try_t *t)
{
    plan_world_t w = { .wide = true, .set = set_paged, .ud = s };
    uint64_t ids[RETURNED_PAGES];
    rules_bytes_t b[2] = {};
    uint32_t n = 0;
    uint32_t since;
    bool ok;

    s->range = (bridge_range_t){ nullptr, 1, (s->pages - 1) * RETURNED_PAGE
        + s->last - 1 };
    for (uint32_t p = 0; p < s->pages; p++)
        if (s->changed >> p & 1)
            ids[n++] = 1ull << 32 | (p * RETURNED_PAGE + (p + 1 < s->pages
                ? 1 + rules_below(r, RETURNED_PAGE - 1)
                : rules_below(r, s->last)));
    ok = !plan_open(&w) && !bridge_run_phase(w.h.w, "update");
    since = ok ? (uint32_t)bridge_read_tick(w.h.w) : 0;
    if (ok)
        b[0] = rules_take(w.h.w, -1);
    ok = ok && b[0].len > 0 && !bridge_run_phase(w.h.w, "update")
        && !bridge_spawn_at(w.h.w, ids, n);
    if (ok)
        b[1] = rules_take(w.h.w, since);
    ok = (ok && b[1].len > 0) || kept_fail(t, "no delta of %u pages: %s",
        s->pages, plan_heard.error);
    ok = ok && judge_pages(s, b[1], t);
    free(b[0].at);
    free(b[1].at);
    plan_close(&w);
    return (ok);
}

/*
** The first world has 5 pages, the last with 1 entry, and all but 1 change. In
** the last world all change, and in the one before it a drawn set of them. An
** apply drops the marks, so the next delta holds more: a seed that moves its
** worlds has none of these.
*/
static bool try_paged(rules_rng_t *r, rules_try_t *t)
{
    paged_t s = {};
    bool ok = true;

    for (uint32_t i = 0; ok && !inputs_moves() && i < RETURNED_TRIES; i++) {
        s.pages = i ? 2 + rules_below(r, RETURNED_PAGES - 1) : 5;
        s.last = !i ? 1 : 1 + rules_below(r, i % 2 ? 4 : RETURNED_PAGE);
        s.changed = (1u << s.pages) - 1;
        if (i == RETURNED_TRIES - 2)
            s.changed = 1 + rules_below(r, s.changed);
        else if (i < RETURNED_TRIES - 2)
            s.changed ^= 1u << rules_below(r, s.pages - 1);
        ok = try_pages(&s, r, t);
    }
    return (ok);
}

static bool open_world(plan_world_t *w, uint32_t i, uint32_t spawns,
    rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
        : "planned", .spawns = spawns };
    const plan_t p = {};

    *w = (plan_world_t){ .wide = true };
    return ((!plan_open(w) && !plan_load(w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

bool rules_returned(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x629a292a367cd507ull };
    const uint32_t under = rules_below(&r, 4)
        ? rules_below(&r, RETURNED_UNDER) : 0;
    const uint32_t spawns = RETURNED_PAGE * (2 + rules_below(&r, 3)) - 1
        - under;
    const plan_module_t m = { .identity = OTHER, .file = "planned-three",
        .spawns = under + 1 + rules_below(&r, RETURNED_PAGE) };
    plan_world_t w[2] = {};
    plan_t p = {};
    int64_t since;
    bool ok;

    ok = open_world(&w[0], 0, spawns, t)
        && open_world(&w[1], 1, spawns, t)
        && kept_carry(&w[0], &w[1], -1, t);
    since = ok ? bridge_read_tick(w[0].h.w) : 0;
    plan_add(&p, "r 2 6 1");
    if (ok && !plan_load(&w[0], &p, &m))
        ok = kept_fail(t, "an init that fails is a load");
    ok = ok && !bridge_run_phase(w[0].h.w, "update")
        && kept_carry(&w[0], &w[1], since, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&w[i]);
    return (ok && try_paged(&r, t));
}
