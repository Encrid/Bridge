/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_model.h"
#include "rules_spoiled.h"

constexpr uint32_t VALUES = 7;
constexpr int64_t ENTRY = 32;
constexpr int64_t HEAD = 128;
constexpr uint64_t THIN = 3;
constexpr uint64_t START = 64;
constexpr uint32_t INDEX = 3;
constexpr uint32_t CELLS = 6;
constexpr uint32_t REFERENCES = 7;
constexpr uint32_t MODULES = 9;
constexpr uint32_t SPAWNS = 4;
constexpr int64_t SEEDS = 2048;
constexpr uint32_t FOUND = PLAN_FILLS + 10;
constexpr uint32_t FRAMES = 6;
constexpr uint32_t TWIN = 5;
constexpr uint32_t TAKEN = 1 << 14;

/* A wrong word that a world took, and the sum of its image after that. */
typedef struct {
    uint32_t k;
    uint32_t now;
    int64_t at;
    uint64_t sum;
} turned_taken_t;

typedef struct {
    model_t m;
    rules_bytes_t base;
    rules_bytes_t good[2];
    uint8_t *now;
    uint32_t got[2];
    uint32_t ranges;
    bool bare;
    turned_taken_t taken[TAKEN];
    uint32_t took;
} turned_t;

/* The last value is that of the word 32 bytes before: 1 entry of a pool. */
static void turn_word(uint8_t *at, int64_t i, uint64_t turn)
{
    uint32_t was;
    uint32_t last;
    uint32_t now;

    memcpy(&was, at + i, 4);
    memcpy(&last, at + (i < ENTRY ? i : i - ENTRY), 4);
    now = (const uint32_t[VALUES]){ was + 1u, was - 1u, was ? 0 : 7,
        UINT32_MAX - (was == UINT32_MAX), was ^ 0x8000'0000u, was + 64u,
        last == was ? was + 2u : last }[turn % VALUES];
    memcpy(at + i, &now, 4);
}

/* A world that took wrong bytes is a valid world: it takes its own image. */
static bool judge_taken(turned_t *x, uint64_t *sum, rules_try_t *t)
{
    bridge_world_t *w = x->m.w.h.w;
    rules_bytes_t own = rules_take(w, -1);
    const bool ok = own.len > 0 && !bridge_apply_image(w, own.at,
        (uint64_t)own.len);

    *sum = rules_hash(own);
    free(own.at);
    if (bridge_run_phase(w, "update") == 1)
        return (kept_fail(t, "the world that took it runs no phase: %s",
            plan_heard.error));
    return ((ok || kept_fail(t, "the world that took it refuses its own "
        "image: %s", plan_heard.error)) && (!bridge_apply_image(w, x->base.at,
        (uint64_t)x->base.len) || kept_fail(t, "the world that took it "
        "refuses the base: %s", plan_heard.error)));
}

/* The world has the base before and after each wrong word. */
static bool try_word(turned_t *x, uint8_t *at, uint32_t k, uint64_t *sum,
    rules_try_t *t)
{
    bridge_world_t *w = x->m.w.h.w;
    int got;

    *sum = 0;
    plan_forget();
    got = bridge_apply_image(w, at, (uint64_t)x->good[k].len);
    x->got[got == 0]++;
    if (got == 0 && !judge_taken(x, sum, t))
        return (false);
    if (got && !plan_heard.count)
        return (kept_fail(t, "a refusal with no text"));
    return (rules_has(w, x->base, x->now, t, got ? "after the refusal"
        : "after the base again"));
}

/*
** 1 of 3 words of the entity index, of the cells and of the references, which
** are 4 of 5 words of an image, and each other word.
*/
static bool is_turned(rules_bytes_t b, int64_t i, uint64_t seed)
{
    uint64_t in = (uint64_t)i;
    const uint32_t part = rules_find_section(b, &in);

    return ((part != INDEX && part != CELLS && part != REFERENCES)
        || in < START || ((uint64_t)i / 4u + seed) % THIN == 0);
}

/* Tries the bytes with the word at a place, and notes the word if it passes. */
static bool try_noted(turned_t *x, uint8_t *at, uint32_t k, int64_t i,
    rules_try_t *t)
{
    turned_taken_t *one = &x->taken[x->took % TAKEN];
    bool ok;

    *one = (turned_taken_t){ .k = k, .at = i };
    memcpy(&one->now, at + i, 4);
    ok = try_word(x, at, k, &one->sum, t);
    x->took += one->sum != 0;
    return (ok);
}

/*
** A module takes ids until it holds one past the end of the index of the image.
** Then the world has the base again. Gives the index that the module held.
*/
static uint32_t hold_past(turned_t *x)
{
    bridge_world_t *w = x->m.w.h.w;
    uint64_t at;
    uint64_t id = 0;
    uint32_t high = UINT32_MAX;
    bool ok = rules_section(x->good[1], INDEX - 1, &at) && at;

    if (ok)
        memcpy(&high, x->good[1].at + at + 16, 4);
    while (ok && (uint32_t)id < high)
        ok = !bridge_spawn(w, "pb:two@0.1.0", &id, 1);
    ok = ok && !bridge_spawn(w, "pb:two@0.1.0", &id, 1)
        && !bridge_apply_image(w, x->base.at, (uint64_t)x->base.len);
    return (ok ? (uint32_t)id + 1u : 0);
}

/* Makes a held id the first free one. False if the image holds no such id. */
static bool free_held(rules_bytes_t b, uint32_t e)
{
    uint64_t len;
    uint32_t *index = spoil_body(b, INDEX - 1, &len);
    uint32_t *one = index + 2 + 3ull * e;

    if (!e || e >= index[0] || one[0] || one[1] != UINT32_MAX)
        return (false);
    one[0] = UINT32_MAX;
    one[1] = index[1];
    index[1] = e;
    return (true);
}

/* The same bytes, but the id that the module lost is free, so it is no fault. */
static bool try_freed(turned_t *x, rules_bytes_t bad, int64_t i, uint32_t was,
    rules_try_t *t)
{
    rules_bytes_t b = rules_guard(bad.at, bad.len);
    const bool ok = b.at && (!free_held(b, was) || try_noted(x, b.at, 1, i, t));

    rules_unguard(b);
    return (ok);
}

/*
** Each word of the modules in turn is an index past the end of the entity
** index. The world held an id there before, and the image has none. The bytes
** with no lost id come first: with the cut index_past, a refusal leaves a mark
** on the id.
*/
static bool try_past(turned_t *x, rules_try_t *t)
{
    rules_bytes_t bad = rules_guard(x->good[1].at, x->good[1].len);
    const uint32_t past = bad.at ? hold_past(x) : 0;
    uint64_t at;
    const uint64_t len = rules_section(bad, MODULES - 1, &at);
    uint32_t was;
    bool ok = past || kept_fail(t, "no id past the image: %s",
        plan_heard.error);

    for (uint64_t i = at + 16; ok && i + 4 <= at + 16 + len; i += 4) {
        memcpy(&was, bad.at + i, 4);
        memcpy(bad.at + i, &past, 4);
        ok = try_freed(x, bad, (int64_t)i, was, t)
            && try_noted(x, bad.at, 1, (int64_t)i, t);
        memcpy(bad.at + i, &was, 4);
    }
    rules_unguard(bad);
    return (ok);
}

/*
** Changes the words of an image and of a delta in turn: docs/extern/
** bridge.h.md, *bridge_apply_image*. 3 seeds in a row reach each place. 7 in a
** row give a word each of its values, and 21 a word of a thin section. Some
** words have 2 equal values. With zeros, only the words of 0 change, each to 1.
*/
static bool try_words(turned_t *x, uint32_t k, bool zeros, rules_try_t *t)
{
    static const uint32_t ONE = 1;
    const int64_t len = x->good[k].len;
    rules_bytes_t bad = rules_guard(x->good[k].at, len);
    uint64_t sum;
    uint32_t was;
    bool ok = bad.at != nullptr;

    for (int64_t i = 0; ok && i + 4 <= len; i += 4) {
        memcpy(&was, bad.at + i, 4);
        if ((zeros && was) || !is_turned(x->good[k], i, t->seed))
            continue;
        turn_word(bad.at, i, t->seed + (uint64_t)i / 4u);
        if (zeros)
            memcpy(bad.at + i, &ONE, 4);
        ok = zeros ? try_word(x, bad.at, k, &sum, t)
            : try_noted(x, bad.at, k, i, t);
        if (!ok)
            printf("turned: seed %llu: word %lld of the %s, which was %u\n",
                (unsigned long long)t->seed, (long long)i / 4, k ? "image"
                : "delta", was);
        memcpy(bad.at + i, &was, 4);
    }
    rules_unguard(bad);
    return (ok);
}

/* The bytes end in the head, or 1 word before their end. */
static bool try_ends(turned_t *x, uint32_t k, rules_try_t *t)
{
    const int64_t len = x->good[k].len;
    rules_bytes_t bad;
    bool ok = true;

    for (int64_t i = 0; ok && i <= HEAD; i++) {
        bad = rules_guard(x->good[k].at, i < HEAD ? i : len - 4);
        plan_forget();
        ok = bad.at && bridge_apply_image(x->m.w.h.w, bad.at,
            (uint64_t)bad.len) == 1 && plan_heard.count == 1;
        rules_unguard(bad);
        if (!ok)
            return (kept_fail(t, "%lld bytes of %lld are taken, or refused "
                "with no text", (long long)bad.len, (long long)len));
    }
    return (ok);
}

/* The ids that the second module found, after those of the first module. */
static uint32_t *find_found(rules_bytes_t b)
{
    static spoil_kinds_t kinds;
    uint32_t *at;

    spoil_read_kinds(b, &kinds);
    at = kinds.systems + 1;
    for (uint32_t i = 0; i < *kinds.systems; i++)
        at = spoil_pass_text(at);
    return (at + 4u + at[0] + at[1]);
}

/* The module reads each type of the first one, and holds each 1 time. */
static bool is_found(const turned_t *x, const uint32_t *ids, uint32_t id)
{
    const uint32_t first = plan_room.far ? PLAN_FILLS : 0;
    char name[16];
    bool found = false;

    for (uint32_t k = 0; k < x->m.type_count; k++) {
        snprintf(name, sizeof(name), "pa:T%u", k);
        found |= plan_find_type(x->m.w.h.w, name) + first == id;
    }
    for (uint32_t i = 1; i < ids[-2] + ids[-1]; i++)
        found &= ids[i] != id;
    return (found);
}

/* Each id in turn takes the place of the first type that a module found. */
static bool try_found(turned_t *x, rules_try_t *t)
{
    const int64_t len = x->good[1].len;
    rules_bytes_t bad = rules_guard(x->good[1].at, len);
    uint32_t *ids = bad.at ? find_found(bad) : nullptr;
    bool ok = ids && ids[-2] + ids[-1];
    bool want;

    for (uint32_t id = 0; ok && id <= FOUND; id++) {
        want = is_found(x, ids, id);
        ids[0] = id;
        plan_forget();
        ok = (bridge_apply_image(x->m.w.h.w, bad.at, (uint64_t)len) == 0)
            == want && (want || strstr(plan_heard.error, "a module found a "
            "type that it cannot find here"));
        if (!ok)
            (void)kept_fail(t, "the id %u of a found type is %s: %s", id,
                want ? "refused" : "taken", plan_heard.error);
    }
    rules_unguard(bad);
    return (ok && !bridge_apply_image(x->m.w.h.w, x->base.at,
        (uint64_t)x->base.len));
}

/*
** A world with no range has no bits for the spare ids, so an image of it has 0
** there. Each of these words in turn has 1 bit.
*/
static bool try_spare(turned_t *x, rules_try_t *t)
{
    rules_bytes_t bad = rules_guard(x->good[1].at, x->good[1].len);
    uint64_t len;
    const uint32_t *index = bad.at ? spoil_body(bad, INDEX - 1, &len)
        : nullptr;
    const uint32_t words = index ? (index[0] + 63u) / 64u * 2u : 0;
    uint32_t *bits = index ? spoil_body(bad, INDEX - 1, &len) + 2
        + (3ull * index[0] + 1u) / 2u * 2u : nullptr;
    bool ok = words != 0;

    for (uint32_t i = 0; ok && i < words; i++) {
        bits[i] = 1u << i % 32u;
        plan_forget();
        ok = bridge_apply_image(x->m.w.h.w, bad.at, (uint64_t)bad.len) == 1
            && strstr(plan_heard.error, "a bit is set past its count");
        bits[i] = 0;
    }
    rules_unguard(bad);
    return (ok || kept_fail(t, "a spare id of a world with no range: %s",
        plan_heard.error));
}

/* A world with no module takes the ids of its types from the bytes. */
static bool try_seeds(turned_t *x, rules_try_t *t)
{
    const int64_t len = x->good[1].len;
    rules_bytes_t bad = rules_guard(x->good[1].at, len);
    plan_world_t w = { .wide = true, .roomy = true };
    uint32_t was;
    bool ok = bad.at && !plan_open_seeded(&w);

    for (int64_t i = 0; ok && i < SEEDS && i + 4 <= len; i += 4) {
        memcpy(&was, bad.at + i, 4);
        turn_word(bad.at, i, t->seed + (uint64_t)i / 4u);
        plan_forget();
        if (!bridge_seed_image(w.h.w, bad.at, (uint64_t)len)) {
            ok = bridge_run_phase(w.h.w, "update") != 1;
            plan_close(&w);
            ok = ok && !plan_open_seeded(&w);
        } else {
            ok = plan_heard.count > 0;
        }
        memcpy(bad.at + i, &was, 4);
    }
    ok = (ok && !bridge_seed_image(w.h.w, bad.at, (uint64_t)len))
        || kept_fail(t, "no seed after wrong ones: %s", plan_heard.error);
    plan_close(&w);
    rules_unguard(bad);
    return (ok);
}

static bool run(const model_t *m, rules_try_t *t)
{
    return ((!bridge_run_phase(m->w.h.w, "update")
        && !bridge_run_phase(m->w.h.w, "present")) || kept_fail(t, "a frame: "
        "%s", plan_heard.error));
}

static void set_ranges(host_t *h, void *ud)
{
    static const bridge_range_t RANGES[2] = { { "pa:one", 100, 150 },
        { nullptr, 300, 200 } };
    const turned_t *x = ud;

    h->cfg.ranges = RANGES;
    h->cfg.range_count = x->ranges;
    if (x->bare)
        h->cfg.budget.references = BRIDGE_NONE;
}

static void set_share(bridge_module_config_t *cfg, void *ud)
{
    const uint32_t *share = ud;

    cfg->persistent = *share;
}

/* 2 types of 1 entity name the same target: only their types differ. */
static void add_twins(plan_t *p)
{
    static const uint64_t MADE[2] = { 0, 1 };
    uint8_t value[PLAYED_SIZE] = {};
    uint32_t seed = 0;

    while (!value[PLAYED[TWIN].ref_at[0]])
        played_fill(value, &PLAYED[TWIN], ++seed, MADE, 2);
    plan_add(p, "c 0 2 %u,1,2,%u,%u,1,3,%u", PLAYED_ATTACH, seed,
        PLAYED_ATTACH, seed);
}

static bool has_references(const model_t *m)
{
    bool has = false;

    for (uint32_t k = 0; k < m->type_count; k++)
        has |= m->types[k].l->ref[0] != 0;
    return (has);
}

/* In 1 of 3 seeds no type has a reference, and the world has no room for 1. */
static bool open_model(turned_t *x, rules_rng_t *r, rules_try_t *t)
{
    bool ok = model_open(&x->m, r, t);

    x->bare = t->seed % 3 == 0;
    while (ok && x->bare && has_references(&x->m)) {
        plan_close(&x->m.w);
        plan_close(&x->m.peer);
        ok = model_open(&x->m, r, t);
    }
    return (ok);
}

/*
** The type comes in 1 frame and goes in the next one. When it comes, an
** observer leaves changes and a message in its queue.
*/
static void leave_changes(plan_t *p, const char *stem, bool bare)
{
    static const uint32_t LAYOUTS[4] = { 4, 1, TWIN, TWIN };
    const played_layout_t *l;

    for (uint32_t i = 0; i < (bare ? 2 : 4); i++) {
        l = &PLAYED[LAYOUTS[i]];
        plan_add(p, "t %u %u %u %u %s:%c %s", 1 + 128 * LAYOUTS[i],
            i == 1 ? BRIDGE_MESSAGE : BRIDGE_TABLE, l->size, l->align, stem,
            "VMRS"[i], l->desc);
    }
    if (!bare)
        add_twins(p);
    plan_add(p, "o 1 0.1.1 - 0,1 -");
    plan_add(p, "a 1 %s", bare ? "0,1" : "0,1,2,3");
    for (uint32_t i = 1; i <= FRAMES; i++) {
        plan_add(p, i > 1 ? "c 0 %u %u,1,0,%u" : "c 0 %u 0,0,0,0,%u,1,0,%u",
            i, i % 2 ? PLAYED_ATTACH : PLAYED_DETACH, i);
        plan_add(p, "c 2 %u %u,1,1,%u,%u,1,0,%u", i, PLAYED_SEND, i,
            PLAYED_ATTACH, i + 9);
    }
}

/*
** 2 modules more each have a share that they write, and find types in a
** phase. The share of the first one grows past that of the second. In 1 of 3
** seeds the world has no range, and in half of the others.
*/
static bool open_world(turned_t *x, rules_rng_t *r, rules_try_t *t)
{
    static const char *const READS[MODEL_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
        "pa:T3", "pa:T4", "pa:T5", "pa:T6", "pa:T7" };
    static const char *const NAMES[2] = { "pb:two@0.1.0", "pc:three@0.1.0" };
    static const char *const FILES[2] = { "planned-two", "planned-three" };
    static const bridge_order_t ORDER[] = { { "pa:one:ca", "pb:two:ca" },
        { "pa:one:cb", "pb:two:ca" }, { "pa:one:ca", "pc:three:ca" },
        { "pa:one:cb", "pc:three:ca" }, { "pb:two:ca", "pc:three:ca" } };
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned", .failures = BRIDGE_NO_LIMIT,
        .split = x->m.type_count % 2 ? 4 : 1 };
    uint32_t share;
    bool ok;

    x->ranges = 2 * rules_below(r, 2);
    x->ranges = t->seed % THIN == 1 ? 0 : x->ranges;
    plan_close(&x->m.w);
    x->m.w.set = set_ranges;
    x->m.w.ud = x;
    x->m.w.order = ORDER;
    x->m.w.order_count = sizeof(ORDER) / sizeof(*ORDER);
    ok = !plan_open(&x->m.w) && !plan_load(&x->m.w, &x->m.plan, &one);
    for (uint32_t i = 0; ok && i < 3; i++) {
        const plan_module_t m = { .identity = NAMES[i % 2],
            .file = FILES[i % 2], .reload = i == 2, .state = set_share,
            .spawns = SPAWNS, .ud = &share, .reads = READS,
            .read_count = x->m.type_count };
        plan_t p = {};

        share = 64 + 128 * i;
        leave_changes(&p, i % 2 ? "pc" : "pb", x->bare);
        plan_add(&p, "s present - - -");
        plan_add(&p, "m %u 1", 40 + 64 * i);
        plan_add(&p, "g %u pa:T 0 0", 1 + rules_below(r, x->m.type_count));
        ok = !plan_load(&x->m.w, &p, &m);
    }
    return (ok || kept_fail(t, "no modules: %s", plan_heard.error));
}

/* A new world takes the word too, and its image is the same. */
static bool take_again(turned_t *x, const turned_taken_t *one,
    rules_try_t *t)
{
    bridge_world_t *w = x->m.w.h.w;
    rules_bytes_t bad = rules_guard(x->good[one->k].at, x->good[one->k].len);
    rules_bytes_t own = {};
    bool ok = bad.at && (one->k || !bridge_apply_image(w, x->base.at,
        (uint64_t)x->base.len));

    if (ok) {
        memcpy(bad.at + one->at, &one->now, 4);
        ok = !bridge_apply_image(w, bad.at, (uint64_t)bad.len);
        own = rules_take(w, -1);
        ok = ok && rules_hash(own) == one->sum;
    }
    free(own.at);
    rules_unguard(bad);
    return (ok || kept_fail(t, "word %lld of the %s is %u: a world took it, "
        "and a new one has another image or refuses it: %s",
        (long long)one->at / 4, one->k ? "image" : "delta", one->now,
        plan_heard.error));
}

/*
** What a world held before an image does not count: a new world with the same
** modules takes each word that the world took, but for those of 0:
** docs/extern/bridge.h.md, *bridge_apply_image*.
*/
static bool judge_new(turned_t *x, rules_rng_t from, rules_try_t *t)
{
    rules_rng_t r;
    bool ok = x->took <= TAKEN || kept_fail(t, "%u words are taken", x->took);

    for (uint32_t i = 0; ok && i < x->took; i++) {
        r = from;
        ok = open_world(x, &r, t) && take_again(x, &x->taken[i], t);
    }
    return (ok);
}

/* The base, a delta that follows it, and the image after that. */
static bool take_all(turned_t *x, rules_try_t *t)
{
    bridge_world_t *w = x->m.w.h.w;
    const uint32_t since = (uint32_t)bridge_read_tick(w);

    x->base = rules_take(w, -1);
    x->now = malloc(x->base.len > 0 ? (size_t)x->base.len : 1);
    if (!x->now || !run(&x->m, t) || bridge_run_phase(w, "update"))
        return (false);
    x->good[0] = rules_take(w, since);
    x->good[1] = rules_take(w, -1);
    return (true);
}

bool rules_turned(rules_try_t *t)
{
    static turned_t x;
    static uint32_t reached[2];
    static uint32_t places;
    rules_rng_t r = { t->seed ^ 0x94d049bb133111ebull };
    rules_rng_t from;
    bool ok;

    plan_room.leaves = true;
    x = (turned_t){};
    inputs_name_dead();
    ok = open_model(&x, &r, t);
    from = r;
    ok = ok && open_world(&x, &r, t) && run(&x.m, t);
    if (ok)
        ok = take_all(&x, t);
    ok = ok && !bridge_apply_image(x.m.w.h.w, x.base.at, (uint64_t)x.base.len)
        && try_ends(&x, 0, t) && try_ends(&x, 1, t)
        && try_found(&x, t) && try_words(&x, 0, false, t)
        && try_words(&x, 1, false, t) && try_past(&x, t)
        && (x.ranges || try_spare(&x, t))
        && (!x.bare || try_words(&x, 0, true, t)) && try_seeds(&x, t)
        && judge_new(&x, from, t) && spoil_refuse_pair(t);
    reached[0] += x.got[0];
    reached[1] += x.got[1];
    places |= 1u << t->seed % THIN;
    rules_need("each place of a thin section", places == (1u << THIN) - 1u);
    rules_need("a wrong word that is refused", reached[0]);
    rules_need("a wrong word that is taken", reached[1]);
    printf("turned: seed %llu: %lld and %lld bytes, %u refused, %u taken\n",
        (unsigned long long)t->seed, (long long)x.good[0].len,
        (long long)x.good[1].len, x.got[0], x.got[1]);
    plan_close(&x.m.w);
    plan_close(&x.m.peer);
    free(x.base.at);
    free(x.now);
    free(x.good[0].at);
    free(x.good[1].at);
    return (ok);
}
