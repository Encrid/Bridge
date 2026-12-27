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
** blocks fill [budget] heap to its last byte. Each second entity has its text in another type. A peer takes the image of this world, and a reload
** gives the first type 1 field more. Each entity keeps its text: *When a type
** changes* in docs/extern/bridge_abi.h.md. The unload then leaves none.
*/
constexpr uint32_t BRIM_MOST = 24;
constexpr uint32_t BRIM_BLOCK = 16;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[2] = { "pa:Text", "pa:Other" };

typedef struct {
    plan_world_t w[2];
    uint32_t count;
    uint32_t policy;
    uint32_t storage;
    uint64_t ids[BRIM_MOST];
    uint32_t len[BRIM_MOST];
    char text[BRIM_MOST][BRIM_BLOCK];
} brim_t;

static void set_heap(host_t *h, void *ud)
{
    const brim_t *s = ud;

    h->cfg.budget.heap = s->count * BRIM_BLOCK;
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

bool rules_brim(rules_try_t *t)
{
    static const uint32_t STORAGES[3] = { BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    static brim_t s;
    rules_rng_t r = { t->seed ^ 0x510e527fade682d1ull };
    bool ok;

    s = (brim_t){ .count = 1 + rules_below(&r, BRIM_MOST),
        .policy = 1 + rules_below(&r, 3), .storage = STORAGES[
        rules_below(&r, 3)] };
    ok = open_worlds(&s, &r, t) && kept_carry(&s.w[0], &s.w[1], -1, t)
        && judge(&s, "after the image", t);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = load(&s, i, true) || kept_fail(t, "no reload: %s",
            plan_heard.error);
    ok = ok && judge(&s, "after the reload", t)
        && kept_carry(&s.w[0], &s.w[1], -1, t)
        && unload(&s, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&s.w[i]);
    return (ok);
}
