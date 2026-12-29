/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** Each text of a world has the smallest block, also a text of 16 bytes, and the
** blocks fill [budget] heap to its last byte. Each second entity has its text in
** another type. A peer takes the image of this world, and a reload gives the
** first type 1 field more. Each entity keeps its text: *When a type changes* in
** docs/extern/bridge_abi.h.md. The unload then leaves none.
**
** Each entity has a reference too. A delta after a change of all of them but 1,
** or of 1 text of 2, has parts of exactly the length of the whole.
**
** [budget] tables and sparse_sets are what the worlds take at most at once. So
** an image has each table that they can hold, before the reload or after it. In
** 1 of 4 seeds the worlds have room for more tables, and no entity has a
** reference before the delta.
**
** A world gives no delta with each page of its index, since the pages are
** longer than the whole. A peer takes such a delta all the same.
*/
constexpr uint32_t BRIM_MOST = 24;
constexpr uint32_t BRIM_BLOCK = 16;
constexpr uint32_t BRIM_PAGE = 64;
constexpr uint32_t BRIM_SETS = 3;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[2] = { "pa:Text", "pa:Other" };

typedef struct {
    plan_world_t w[2];
    uint32_t count;
    uint32_t policy;
    uint32_t storage;
    uint32_t tables;
    bool spare;
    uint64_t ids[BRIM_MOST];
    uint32_t len[BRIM_MOST];
    char text[BRIM_MOST][BRIM_BLOCK];
} brim_t;

static void set_heap(host_t *h, void *ud)
{
    const brim_t *s = ud;

    h->cfg.budget.heap = s->count * BRIM_BLOCK;
    h->cfg.budget.entities = BRIM_PAGE + 1;
    if (s->spare)
        return;
    h->cfg.budget.tables = s->tables;
    h->cfg.budget.sparse_sets = s->storage == BRIDGE_SPARSE_SET
        ? BRIM_SETS : BRIDGE_NONE;
}

static bool load(brim_t *s, uint32_t i, bool again)
{
    const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
        : "planned", .reload = again };
    plan_t p = {};

    plan_add(&p, "p %u", s->policy);
    plan_add(&p, again ? "t 1 %u 12 4 %s { bridge_text_t s; uint32_t z; }"
        : "t 1 %u 8 4 %s { bridge_text_t s; }", s->storage, NAMES[0]);
    plan_add(&p, "p %u", s->policy);
    plan_add(&p, "t 1 %u 8 4 %s { bridge_text_t s; }", s->storage, NAMES[1]);
    plan_add(&p, "t 1 %u 8 8 pa:Link { bridge_ref_clear_t a; }",
        (uint32_t)BRIDGE_TABLE);
    return (!plan_load(&s->w[i], &p, &m));
}

/* Gives this entity this text. False if the heap has no room. */
static bool give(brim_t *s, uint32_t k, uint32_t len)
{
    alignas(8) uint8_t value[8 + BRIM_BLOCK] = {};
    const uint32_t head[2] = { 8, len };
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(s->w[0].h.w,
        NAMES[k % 2]), s->ids[k], value };

    memcpy(value, head, sizeof(head));
    memcpy(value + 8, s->text[k], len);
    return (!bridge_write(s->w[0].h.w, ME, &e, 1));
}

/* Each entity that the step links names itself, or this target. */
static bool link_each(const brim_t *s, uint32_t end, const uint64_t *target)
{
    bridge_world_t *w = s->w[0].h.w;
    bridge_edit_t e[BRIM_MOST];

    for (uint32_t k = 0; k < end; k++)
        e[k] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
            plan_find_type(w, "pa:Link"), s->ids[k],
            target ? target : &s->ids[k] };
    return (!end || !bridge_write(w, ME, e, end));
}

static bool open_worlds(brim_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_budget_t used = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        s->w[i] = (plan_world_t){ .wide = true, .set = set_heap, .ud = s };
        ok = !plan_open(&s->w[i]) && load(s, i, false);
    }
    ok = ok && !bridge_spawn(s->w[0].h.w, ME, s->ids, s->count);
    for (uint32_t k = 0; ok && k < s->count; k++) {
        s->len[k] = 1 + rules_below(r, BRIM_BLOCK);
        for (uint32_t c = 0; c < s->len[k]; c++)
            s->text[k][c] = (char)('a' + rules_below(r, 26));
        ok = give(s, k, s->len[k]);
    }
    ok = ok && (s->spare || link_each(s, s->count, nullptr));
    if (!ok)
        return (kept_fail(t, "no world: %s", plan_heard.error));
    (void)bridge_usage(s->w[0].h.w, &used, nullptr);
    return (used.heap == s->count * BRIM_BLOCK || kept_fail(t, "%u texts "
        "take %lld bytes of the heap", s->count, (long long)used.heap));
}

static bool judge(const brim_t *s, const char *when, rules_try_t *t)
{
    const void *at;
    int64_t n;

    for (uint32_t i = 0; i < 2; i++)
        for (uint32_t k = 0; k < s->count; k++) {
            at = nullptr;
            n = bridge_read_list(s->w[i].h.w, (bridge_list_ref_t){ s->ids[k],
                plan_find_type(s->w[i].h.w, NAMES[k % 2]), 0 }, &at, nullptr);
            if (n != s->len[k] || memcmp(at, s->text[k], s->len[k]))
                return (kept_fail(t, "%s: the text %u of the world %u is not "
                    "the one that it got", when, k, i));
        }
    return (true);
}

/* The unload takes each text, whatever its policy does to the entities. */
static bool unload(const brim_t *s, rules_try_t *t)
{
    bridge_budget_t used = {};

    for (uint32_t i = 0; i < 2; i++)
        if (bridge_unload(s->w[i].h.w, ME) || bridge_usage(s->w[i].h.w,
            &used, nullptr) || used.heap)
            return (kept_fail(t, "policy %u, storage %u: %lld bytes of the "
                "heap stay after the unload", s->policy, s->storage,
                (long long)used.heap));
    return (true);
}

static bool cut_text(const brim_t *s, uint32_t k)
{
    bridge_world_t *w = s->w[0].h.w;
    const bridge_edit_t e = { BRIDGE_EDIT_DETACH, plan_find_type(w,
        NAMES[k % 2]), s->ids[k], nullptr };

    return (!bridge_write(w, ME, &e, 1));
}

/* Writes each page of the index of an image. Gives the end of the pages. */
static uint8_t *put_pages(uint8_t *to, const uint8_t *index)
{
    uint32_t high;
    uint32_t v[4] = {};
    const uint8_t *bits;

    memcpy(&high, index, 4);
    memcpy(v, index, 8);
    v[2] = (high + BRIM_PAGE - 1) / BRIM_PAGE;
    bits = index + 8 + (12ull * high + 7) / 8 * 8;
    memcpy(to, v, 16);
    to += 16;
    for (uint32_t p = 0; p < v[2]; p++) {
        const uint32_t first = p * BRIM_PAGE;
        const uint32_t n = high - first < BRIM_PAGE ? high - first : BRIM_PAGE;

        memcpy(to, &p, 4);
        memcpy(to + 8, index + 8 + 12ull * first, 12ull * n);
        to += 8 + (12ull * n + 7) / 8 * 8;
        memcpy(to, bits + 8ull * p, 8);
        memcpy(to + 8, bits + 8ull * (v[2] + p), 8);
        to += 16;
    }
    return (to);
}

/*
** The other world takes the first image, and then the delta to the second one
** with each page of the index. It gives the bytes of the second one:
** docs/extern/bridge.h.md, *bridge_apply_image*.
*/
static bool judge_pages(const brim_t *s, const rules_bytes_t b[3],
    rules_try_t *t)
{
    bridge_world_t *w = s->w[1].h.w;
    uint8_t *all = calloc(1, (size_t)(b[2].len + b[1].len + 4 * BRIM_PAGE));
    uint64_t at[2];
    const uint64_t len = rules_section(b[2], 2, &at[0]);
    const uint64_t next = at[0] + 16 + (len + 7) / 8 * 8;
    rules_bytes_t is = {};
    uint8_t *end;
    uint64_t n[2];
    bool ok;

    (void)rules_section(b[1], 2, &at[1]);
    if (!all || !at[0] || !at[1])
        return (free(all), kept_fail(t, "an image has no index"));
    memcpy(all, b[2].at, at[0] + 16);
    end = put_pages(all + at[0] + 16, b[1].at + at[1] + 16);
    n[0] = (uint64_t)(end - all) - at[0] - 16;
    memcpy(end, b[2].at + next, (uint64_t)b[2].len - next);
    n[1] = (uint64_t)(end - all) + (uint64_t)b[2].len - next;
    memcpy(all + at[0] + 8, &n[0], 8);
    memcpy(all + 24, &n[1], 8);
    ok = !bridge_apply_image(w, b[0].at, (uint64_t)b[0].len)
        && !bridge_apply_image(w, all, n[1]);
    if (ok)
        is = rules_take(w, -1);
    ok = ok && is.len == b[1].len && !memcmp(is.at, b[1].at,
        (size_t)is.len);
    free(is.at);
    free(all);
    return (ok || kept_fail(t, "a delta with each page of its index does "
        "not give the image that it leads to: %s", plan_heard.error));
}

/*
** The first step changes 1 reference, the second one all of them but 1, to the
** last entity of the world. Each step after them takes the last text away. A
** block goes 1 step after its text, so the last step takes none. The references
** of the first step come in parts, if there are 3.
*/
static bool judge_parts(const brim_t *s, rules_try_t *t)
{
    bridge_world_t *w = s->w[0].h.w;
    const uint32_t more = BRIM_PAGE - s->count;
    uint64_t far[BRIM_PAGE];
    bool ok = !bridge_spawn(w, ME, far, more)
        && (!s->spare || link_each(s, s->count, nullptr));
    bool same = true;

    for (uint32_t i = 0; ok && same && i <= s->count + 1; i++) {
        const rules_bytes_t was = rules_take(w, -1);
        const int64_t since = bridge_read_tick(w);
        rules_bytes_t b[2];
        uint64_t at;

        ok = i > 1 && i <= s->count ? cut_text(s, s->count + 1 - i)
            : link_each(s, i ? s->count - 1 : 1, &far[more - 1]);
        b[0] = rules_take(w, -1);
        b[1] = rules_take(w, since);
        ok = ok && was.at && b[0].at && b[1].at;
        if (ok)
            inputs_judge_delta(was, b[0], b[1]);
        if (ok && !i && s->count > 2 && rules_section(b[1], 6, &at))
            ok = b[1].at[at + 16 + 12] == 1;
        if (ok && !i)
            same = judge_pages(s, (rules_bytes_t[3]){ was, b[0], b[1] }, t);
        free(was.at);
        free(b[0].at);
        free(b[1].at);
    }
    if (!same)
        return (false);
    return (ok || kept_fail(t, "1 changed reference of %u comes with all of "
        "them, or a step is refused: %s", s->count, plan_heard.error));
}

bool rules_brim(rules_try_t *t)
{
    static const uint32_t STORAGES[3] = { BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    static brim_t s;
    static uint32_t seen[3][2];
    const uint32_t which = (uint32_t)((t->seed + 2) % 3);
    const bool one = (t->seed + 2) / 3 % 2 == 0;
    rules_rng_t r = { t->seed ^ 0x510e527fade682d1ull };
    uint32_t least = UINT32_MAX;
    bool ok;

    s = (brim_t){ .count = one ? 1 : 2 + rules_below(&r, BRIM_MOST - 1),
        .policy = 1 + rules_below(&r, 3), .storage = STORAGES[which],
        .spare = t->seed % 8 == 7 || t->seed % 8 == 0 };
    s.tables = s.storage != BRIDGE_TABLE ? 1 : s.count > 1 ? 4 : 2;
    ok = open_worlds(&s, &r, t) && kept_carry(&s.w[0], &s.w[1], -1, t)
        && judge(&s, "after the image", t);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = load(&s, i, true) || kept_fail(t, "no reload: %s",
            plan_heard.error);
    ok = ok && judge(&s, "after the reload", t)
        && kept_carry(&s.w[0], &s.w[1], -1, t)
        && judge_parts(&s, t) && unload(&s, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&s.w[i]);
    seen[which][one]++;
    for (uint32_t i = 0; i < 6; i++)
        least = seen[i / 2][i % 2] < least ? seen[i / 2][i % 2] : least;
    rules_need("each storage with 1 text, and with more", least);
    return (ok);
}
