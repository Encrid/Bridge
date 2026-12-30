/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_abi.h"
#include "rules_inputs.h"
#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** The share of a module grows at each reload, and a neighbour takes the bytes
** after it each time, so the share gets a drawn count of ranges: also more
** than the list of the owned ranges holds. The module reads the first ranges
** there, and its rows of access. It takes the new bytes of its share, and they
** lie in a range of the list: docs/extern/bridge_abi.h.md, *owned*.
*/
constexpr uint32_t RANGED_MOST = 10;
constexpr uint32_t MOVED_SHARE = 64;

/* The cells of 1 type, and the count and the 8 ranges after them. */
constexpr uint32_t BARE_TABLES = 15;
constexpr int64_t BARE_SPANS = 4 * (BARE_TABLES + 1 + 5) + 4
    + 8 * BRIDGE_OWNED_CAP;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w;
    int64_t share;
    int64_t listed;
    uint32_t fresh;
} ranged_t;

static void state_share(bridge_module_config_t *cfg, void *ud)
{
    const ranged_t *s = ud;

    cfg->persistent = s->share;
}

static void set_arena(host_t *h, void *)
{
    h->cfg.budget.persistent = 1 << 14;
    h->cfg.budget.modules = RANGED_MOST + 1;
}

static bool load(ranged_t *s, bool again)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = again, .state = state_share, .ud = s };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "l 3");
    plan_add(&p, "m %u 0", s->fresh);
    plan_add(&p, "s update 0.1.1,1.2.1 - -");
    return (!plan_load(&s->w, &p, &m));
}

static bool load_next(ranged_t *s, uint32_t k)
{
    char identity[24];
    const plan_module_t m = { .identity = identity, .file = "planned-two",
        .state = state_share, .ud = s };
    const plan_t p = {};

    (void)snprintf(identity, sizeof(identity), "n%u:next@0.1.0", k);
    return (!plan_load(&s->w, &p, &m));
}

/* The module reads the ranges of its share, but no more than 8 of them. */
static bool judge(const ranged_t *s, uint32_t ranges, rules_try_t *t)
{
    const uint32_t want = ranges < BRIDGE_OWNED_CAP ? ranges
        : BRIDGE_OWNED_CAP;

    for (uint32_t i = 0; i < plan_heard.count; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        if (!strcmp(k->text, "owned") && k->arg[0] == want
            && k->arg[1] == s->listed && !plan_heard.strange)
            return (true);
    }
    return (kept_fail(t, "of %u ranges the module does not read %u with %lld "
        "bytes", ranges, want, (long long)s->listed));
}

/* The module takes the first bytes that it did not take before. */
static bool put_taking(plan_world_t *w, const char *identity, int64_t share,
    uint32_t takes, bool again)
{
    ranged_t s = { .share = share };
    const plan_module_t m = { .identity = identity, .file = "planned-two",
        .reload = again, .state = state_share, .ud = &s };
    plan_t p = {};

    if (takes)
        plan_add(&p, "m %u 0", takes);
    return (!plan_load(w, &p, &m));
}

static bool put(plan_world_t *w, const char *identity, int64_t share,
    bool again)
{
    return (put_taking(w, identity, share, MOVED_SHARE, again));
}

static void set_five(host_t *h, void *)
{
    h->cfg.budget.persistent = 5 * MOVED_SHARE;
    h->cfg.track_changes = BRIDGE_TRUE;
}

/* A take copies the bytes of the shares, to tell the next changes. */
static bool take_marks(plan_world_t *w, int64_t *since)
{
    const rules_bytes_t image = rules_take(w->h.w, -1);

    free(image.at);
    *since = (int64_t)bridge_read_tick(w->h.w);
    return (image.len > 0);
}

/*
** The first range of a share moves to a place whose bytes an earlier take saw,
** and its last range stays. A peer that never had bytes there gets them: each
** range of the arena is full. In places of 1 share: the free one, the one of a
** module between of 2 places, the last range, and the first range of before.
*/
static bool judge_moved(rules_try_t *t)
{
    plan_world_t w[2] = { { .set = set_five }, { .set = set_five } };
    int64_t since;
    bool ok;

    ok = !plan_open(&w[0]) && !plan_open(&w[1])
        && put(&w[0], "pf:first@0.1.0", MOVED_SHARE, false)
        && put(&w[0], "ph:hole@0.1.0", 2 * MOVED_SHARE, false)
        && put(&w[0], "px:next@0.1.0", MOVED_SHARE, false)
        && put(&w[0], ME, MOVED_SHARE, false)
        && take_marks(&w[0], &since)
        && !bridge_unload(w[0].h.w, "px:next@0.1.0")
        && put(&w[0], ME, 2 * MOVED_SHARE, true)
        && !bridge_unload(w[0].h.w, "pf:first@0.1.0")
        && put(&w[1], "ph:hole@0.1.0", 2 * MOVED_SHARE, false)
        && put(&w[1], ME, MOVED_SHARE, false)
        && put(&w[1], ME, 2 * MOVED_SHARE, true)
        && take_marks(&w[0], &since) && kept_carry(&w[0], &w[1], -1, t)
        && !bridge_unload(w[0].h.w, ME)
        && put(&w[0], ME, MOVED_SHARE, false)
        && put(&w[0], ME, 2 * MOVED_SHARE, true)
        && kept_carry(&w[0], &w[1], since, t);
    plan_close(&w[1]);
    plan_close(&w[0]);
    return (ok || kept_fail(t, "no share that moved: %s", plan_heard.error));
}

/* The bytes that the module holds, as its row of the usage states them. */
static uint64_t get_share(const plan_world_t *w)
{
    bridge_module_usage_row_t rows[4] = {};
    const int n = bridge_module_usage(w->h.w, rows, 4);
    uint64_t share = UINT64_MAX;

    for (int i = 0; i < n && i < 4; i++)
        if (!strcmp(rows[i].identity, ME))
            share = rows[i].persistent;
    return (share);
}

/*
** A share, the larger one that a reload made of it, and what the next reload
** states. The first and the last one can be none.
*/
typedef struct {
    int64_t had;
    int64_t grown;
    int64_t wants;
} brought_t;

/*
** Each world states the smaller share. World 0 then states the larger one, and
** its image brings it to world 1. World 2 had it too, and lost it by an unload.
*/
static bool bring(plan_world_t w[3], const brought_t *b, rules_try_t *t)
{
    const uint32_t first = b->had > 0 ? 8 : 0;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3; i++)
        ok = !plan_open(&w[i]) && put_taking(&w[i], ME, b->had, first, false)
            && (i == 1 || put_taking(&w[i], ME, b->grown, 8, true));
    ok = (ok && !bridge_unload(w[2].h.w, ME) && put_taking(&w[2], ME, b->had,
        first, false)) || kept_fail(t, "no larger share: %s",
            plan_heard.error);
    return (ok && kept_give(&w[0], &w[1], t) && kept_give(&w[0], &w[2], t));
}

/*
** An image brings a larger share than the module of the world states. The next
** reload can state each share that is not less than its own one. The module then
** holds the larger one of the two, takes all the rest of it, and the image is
** that of a world whose module stated the larger share: *bridge_reload* of
** docs/extern/bridge.h.md. A new world gets the larger share from the image only,
** and that is after its load. So it cannot load the version that takes the rest,
** and meets the next one, which takes no bytes.
*/
static bool judge_brought(const brought_t *b, rules_try_t *t)
{
    plan_world_t w[3] = { { .set = set_five }, { .set = set_five },
        { .set = set_five } };
    const int64_t most = b->wants > b->grown ? b->wants : b->grown;
    const uint64_t due = ((uint64_t)most + 7) / 8 * 8;
    const uint32_t rest = b->wants > 0 ? (uint32_t)due - 8 - 8 * (b->had > 0)
        : 0;
    rules_bytes_t image = {};
    rules_bytes_t own;
    bool ok = bring(w, b, t);

    for (uint32_t i = 0; ok && i < 3; i++) {
        inputs_be_calm(i && b->wants < b->grown);
        ok = put_taking(&w[i], ME, i ? b->wants : most, rest, true)
            || kept_fail(t, "an image brings %lld bytes to world %u, and a "
                "reload with %lld is refused: %s", (long long)b->grown, i,
                (long long)b->wants, plan_heard.error);
        ok = ok && (get_share(&w[i]) == due || kept_fail(t, "a share of %lld "
            "bytes becomes %llu by a reload with %lld", (long long)b->grown,
            (unsigned long long)get_share(&w[i]), (long long)b->wants));
        own = rules_take(w[i].h.w, -1);
        if (!i)
            image = own;
        inputs_be_calm(false);
        ok = ok && rules_same(image, own, t, "a world with a share that an "
            "image brought") && (put_taking(&w[i], ME, i ? b->wants : most,
                0, true) || kept_fail(t, "no next reload: %s",
                    plan_heard.error));
        if (i)
            free(own.at);
    }
    free(image.at);
    for (uint32_t i = 3; i > 0; i--)
        plan_close(&w[i - 1]);
    return (ok);
}

/*
** The next reload states what the module stated before, a share up to the one
** of the image, or a larger one.
*/
static bool try_brought(rules_rng_t *r, rules_try_t *t)
{
    const bool none = !rules_below(r, 3);
    const int64_t least = none ? 1 : 1 + rules_below(r, MOVED_SHARE);
    brought_t b = { .had = none ? BRIDGE_NONE : least,
        .grown = MOVED_SHARE + 1 + rules_below(r, MOVED_SHARE) };
    bool ok;

    b.wants = b.had;
    ok = judge_brought(&b, t);
    b.wants = least + rules_below(r, (uint32_t)(b.grown - least) + 1);
    ok = ok && judge_brought(&b, t);
    b.wants = b.grown + 1 + rules_below(r, MOVED_SHARE);
    return (ok && judge_brought(&b, t));
}

/*
** Bridge refuses an image by its last section, after it read the shares, or by
** the shares, where the first one has 2 ranges only: its next place is then not in
** the second one. So the world still has each range of the share, also those that
** a reload or an image gave.
*/
static bool judge_refused(ranged_t *s, bool fewer, rules_try_t *t)
{
    const rules_bytes_t was = rules_take(s->w.h.w, -1);
    const rules_bytes_t bad = rules_take(s->w.h.w, -1);
    rules_bytes_t now = {};
    uint64_t len = 0;
    bool ok = was.at && bad.at;

    if (ok && fewer)
        memcpy(spoil_find_share(bad), (uint32_t[2]){ 2, 2 }, 8);
    if (ok)
        spoil_body(bad, SPOIL_MESSAGES, &len)[0] = UINT32_MAX - 7u;
    plan_forget();
    ok = ok && len && bridge_apply_image(s->w.h.w, bad.at,
        (uint64_t)bad.len) && plan_said(fewer
        ? "the use of a share is outside the share"
        : "its messages are more than [budget] messages");
    if (ok)
        now = rules_take(s->w.h.w, -1);
    else
        (void)kept_fail(t, "no image refused after the shares: %s",
            plan_heard.error);
    ok = ok && rules_same(was, now, t, "a world after an image it refused");
    free(now.at);
    free(bad.at);
    free(was.at);
    return (ok);
}

/* A peer that never made its share larger takes all the ranges by an image. */
static bool judge_peer(ranged_t *s, uint32_t count, rules_try_t *t)
{
    static ranged_t peer;
    bool ok;

    peer = (ranged_t){ .w = { .set = set_arena }, .share = 16, .fresh = 16 };
    ok = !plan_open(&peer.w) && load(&peer, false);
    for (uint32_t k = 1; ok && k < count; k++)
        ok = load_next(&peer, k);
    if (!ok)
        (void)kept_fail(t, "no peer: %s", plan_heard.error);
    ok = ok && kept_carry(&s->w, &peer.w, -1, t)
        && judge_refused(&peer, true, t);
    plan_close(&peer.w);
    return (ok);
}

static void set_bare(host_t *h, void *)
{
    h->cfg.budget.persistent = 1 << 14;
    h->cfg.budget.modules = RANGED_MOST + 1;
    h->cfg.budget.tables = BARE_TABLES;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
}

static void state_bare(bridge_module_config_t *cfg, void *ud)
{
    state_share(cfg, ud);
    cfg->spans = BARE_SPANS;
}

static bool load_bare(ranged_t *s, bool again)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = again, .state = state_bare, .ud = s };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "l 7");
    return (!plan_load(&s->w, &p, &m));
}

/*
** The spans of a module with no system end at its owned ranges, so the list of 8
** ranges fills them to the last byte: docs/extern/bridge_abi.h.md, *The span
** region*. The shutdown of the module reads the list.
*/
static bool judge_bare(rules_try_t *t)
{
    static ranged_t s;
    bridge_module_usage_row_t row = {};
    bool ok;

    s = (ranged_t){ .w = { .set = set_bare }, .share = 16 };
    ok = !plan_open_seeded(&s.w) && load_bare(&s, false);
    for (uint32_t k = 1; ok && k < BRIDGE_OWNED_CAP; k++) {
        const int64_t own = s.share;

        s.share = 16;
        ok = load_next(&s, k);
        s.share = own + 16;
        ok = ok && load_bare(&s, true);
    }
    s.listed = s.share;
    ok = ok && !bridge_run_phase(s.w.h.w, "update")
        && bridge_module_usage(s.w.h.w, &row, 1) == BRIDGE_OWNED_CAP
        && row.spans_peak == BARE_SPANS;
    plan_forget();
    ok = ok && !bridge_unload(s.w.h.w, ME);
    if (!ok)
        (void)kept_fail(t, "no module with %lld bytes of spans, and it wrote "
            "%u: %s", (long long)BARE_SPANS, row.spans_peak,
            plan_heard.error);
    ok = ok && judge(&s, BRIDGE_OWNED_CAP, t);
    plan_close(&s.w);
    return (ok);
}

bool rules_ranged(rules_try_t *t)
{
    static ranged_t s;
    static uint32_t full;
    rules_rng_t r = { t->seed ^ 0x67332667ffc00b31ull };
    const uint32_t count = 4 + rules_below(&r, RANGED_MOST - 3);
    int64_t own = 16;
    bool ok;

    s = (ranged_t){ .w = { .set = set_arena }, .share = own,
        .listed = own, .fresh = (uint32_t)own };
    ok = !plan_open(&s.w) && load(&s, false);
    for (uint32_t k = 1; ok && k < count; k++) {
        s.share = 16;
        ok = load_next(&s, k);
        s.share = 16 + 8 * rules_below(&r, 8);
        s.fresh = (uint32_t)s.share;
        own += s.share;
        s.listed += k < BRIDGE_OWNED_CAP ? s.share : 0;
        s.share = own;
        plan_forget();
        ok = ok && load(&s, true) && !bridge_run_phase(s.w.h.w, "update")
            && judge(&s, k + 1, t);
    }
    full += ok && count >= 8;
    if (!ok)
        (void)kept_fail(t, "no larger share: %s", plan_heard.error);
    ok = ok && judge_refused(&s, false, t) && judge_peer(&s, count, t);
    plan_close(&s.w);
    ok = ok && judge_moved(t) && judge_bare(t) && try_brought(&r, t);
    rules_need("a share of 8 ranges or more", full);
    return (ok);
}
