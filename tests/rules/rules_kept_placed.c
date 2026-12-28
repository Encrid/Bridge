/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/* The bits of 256 entities fill their words, and those of 170 do not. */
constexpr uint32_t PLACED_MOST = 256;
constexpr uint32_t PLACED_FEW = 170;
constexpr uint32_t PLACED_RANGES = 3;
constexpr uint32_t PLACED_STEPS = 60;
constexpr uint32_t PLACED_LIST = 12;
constexpr uint32_t PLACED_REFS = 6;
constexpr uint32_t PLACED_INDEX = 2;
constexpr uint32_t PLACED_MODULES = 8;
constexpr uint32_t PLACED_LAST = UINT32_MAX;

static const char ME[] = "pa:one@0.1.0";

/*
** The generation that each index has now, and the range that it lies in. The
** module spawns from the range home, or from the common space with 0.
*/
typedef struct {
    plan_world_t w;
    bridge_range_t g[PLACED_RANGES];
    uint32_t spawns;
    uint32_t home;
    uint32_t entities;
    uint32_t born[PLACED_MOST];
    uint32_t range[PLACED_MOST];
    bool turned[PLACED_MOST];
    bool alive[PLACED_MOST];
    bool late;
} placed_t;

static void set_ranges(host_t *h, void *ud)
{
    const placed_t *s = ud;

    h->cfg.budget.entities = s->entities;
    h->cfg.budget.references = BRIDGE_NONE;
    h->cfg.ranges = s->g;
    h->cfg.range_count = PLACED_RANGES;
}

/*
** The count of ids of a range from first. In 1 range of 3 the next word of the
** bits of the free ids begins where the range ends.
*/
static uint32_t draw_count(uint32_t first, rules_rng_t *r)
{
    const uint32_t count = 1 + rules_below(r, 36);
    const uint32_t left = 64 - first % 64;

    return (left > 36 || rules_below(r, 3) ? count : left);
}

/*
** Ranges that touch or not, in any order. The last one that holds a list of
** ids can name the module.
*/
static bool open_world(placed_t *s, uint32_t entities, rules_rng_t *r,
    rules_try_t *t)
{
    const uint32_t turn = rules_below(r, PLACED_RANGES);
    uint32_t next = 1 + rules_below(r, 24);
    plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "l 5");
    plan_add(&p, "s update - - -");
    *s = (placed_t){ .w = { .set = set_ranges, .wide = true },
        .entities = entities,
        .spawns = 1 + rules_below(r, PLACED_LIST) };
    s->w.ud = s;
    m.spawns = s->spawns;
    for (uint32_t i = 0; i < PLACED_MOST; i++)
        s->born[i] = 1;
    for (uint32_t i = 0; i < PLACED_RANGES; i++) {
        const uint32_t k = (turn + i) % PLACED_RANGES;

        s->g[k] = (bridge_range_t){ nullptr, next, draw_count(next,
            r) };
        if (s->g[k].count >= PLACED_LIST && rules_below(r, 2)) {
            s->g[s->home ? s->home - 1 : k].module = nullptr;
            s->g[k].module = "pa:one";
            s->home = k + 1;
        }
        for (uint32_t n = 0; n < s->g[k].count; n++)
            s->range[next++] = k + 1;
        next += rules_below(r, 2) * rules_below(r, 9);
    }
    return ((!plan_open(&s->w) && !plan_load(&s->w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

static uint32_t ended;
static uint32_t dropped;
static uint32_t more;

/* The free indices of range k, or of the common space with 0. */
static uint32_t count_free(const placed_t *s, uint32_t k)
{
    uint32_t n = 0;

    for (uint32_t i = 1; i < s->entities; i++)
        n += s->range[i] == k && !s->alive[i];
    return (n);
}

static bool answers(int got, const char *want, rules_try_t *t)
{
    return ((!got == !want[0] && !strcmp(plan_heard.error, want))
        || kept_fail(t, "a spawn gives %d and says '%s', and the model says "
            "'%s'", got, plan_heard.error, want));
}

/* The lowest free indices, each with the generation that it has. */
static bool try_in(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t k = s->home ? (s->home + rules_below(r, PLACED_RANGES
        - 1)) % PLACED_RANGES : rules_below(r, PLACED_RANGES);
    const uint32_t room = count_free(s, k + 1);
    const uint32_t count = rules_below(r, 3) ? rules_below(r, PLACED_LIST)
        : room + rules_below(r, 2);
    uint64_t ids[PLACED_MOST] = {};
    char want[PLAN_LINE] = "";
    uint32_t n = 0;

    if (count > room)
        snprintf(want, sizeof(want), "the host spawns nothing: range %u has "
            "%u free ids, and %u are asked", k, room, count);
    if (!answers(bridge_spawn_in(s->w.h.w, k, ids, count), want, t))
        return (false);
    for (uint32_t i = 1; !want[0] && n < count; i++) {
        if (s->range[i] != k + 1 || s->alive[i])
            continue;
        if (ids[n++] != ((uint64_t)s->born[i] << 32 | i))
            return (kept_fail(t, "range %u gives the id %llx for the index "
                "%u", k, (unsigned long long)ids[n - 1], i));
        s->alive[i] = true;
    }
    return (true);
}

/* Why the id i of a list names no place, or nothing. */
static const char *find_why(const placed_t *s, const uint64_t *ids,
    uint32_t i)
{
    const uint32_t index = (uint32_t)ids[i];
    const uint32_t born = (uint32_t)(ids[i] >> 32);

    if (index >= s->entities || !s->range[index])
        return ("is in no range");
    if (!born || born == PLACED_LAST)
        return ("has the generation 0 or 4294967295");
    for (uint32_t k = 0; k < i; k++)
        if ((uint32_t)ids[k] == index)
            return ("is not free");
    return (s->alive[index] ? "is not free" : nullptr);
}

/*
** The host names each id: all of the list, or none. It leaves the range of the
** module alone, since only the module knows which ids it holds there.
*/
static bool try_at(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t odd = rules_below(r, 6);
    const uint32_t count = rules_below(r, 5);
    const uint32_t border[4] = { 0, 1, PLACED_LAST - 1, PLACED_LAST };
    const char *why = nullptr;
    char want[PLAN_LINE] = "";
    uint64_t ids[4];
    uint32_t i;

    for (i = 0; i < count; i++) {
        uint32_t at = rules_below(r, s->entities);

        while (at && ((i != odd && (!s->range[at] || s->alive[at]))
            || (s->home && s->range[at] == s->home)))
            at--;
        ids[i] = (uint64_t)(i == odd || rules_below(r, 2) ? border[i == odd
            ? rules_below(r, 4) : 1 + rules_below(r, 2)] : s->born[at]) << 32
            | (at ? at : s->entities);
    }
    for (i = 0; !why && i < count; i++)
        why = find_why(s, ids, i);
    if (why)
        snprintf(want, sizeof(want), "the host spawns nothing: id %u of the "
            "list, at the index %u, %s", i - 1, (uint32_t)ids[i - 1], why);
    if (!answers(bridge_spawn_at(s->w.h.w, ids, count), want, t))
        return (false);
    for (i = 0; !why && i < count; i++) {
        s->alive[(uint32_t)ids[i]] = true;
        s->born[(uint32_t)ids[i]] = (uint32_t)(ids[i] >> 32);
    }
    return (true);
}

/* A module takes from its space, no more at once than its spawns. */
static bool try_spawn(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t count = rules_below(r, s->spawns + 2);
    const bool fits = count <= s->spawns
        && count <= count_free(s, s->home);
    uint64_t ids[PLACED_LIST + 1] = {};
    const int got = bridge_spawn(s->w.h.w, ME, ids, count);
    uint32_t index;

    s->late |= count != 0;
    if (!got != fits)
        return (kept_fail(t, "a spawn of %u of %u gives %d, and %u are free: "
            "%s", count, s->spawns, got, count_free(s, s->home),
            plan_heard.error));
    for (uint32_t i = 0; fits && i < count; i++) {
        index = (uint32_t)ids[i];
        if (index >= s->entities || s->range[index] != s->home
            || s->alive[index] || ids[i] >> 32 != s->born[index])
            return (kept_fail(t, "a module gets the id %llx",
                (unsigned long long)ids[i]));
        s->alive[index] = true;
    }
    return (true);
}

static uint32_t get_next(uint32_t born)
{
    return (born == PLACED_LAST - 1 ? 1 : born + 1);
}

/*
** The index of an image shows the generation of each entity. A reload drops so
** many ids that the module held: each of them has its next generation, and each
** other index has the one that it had.
*/
static bool drop(placed_t *s, uint32_t count, rules_try_t *t)
{
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    uint32_t found = 0;
    uint32_t high = 0;
    uint32_t born;
    uint64_t at = 0;
    bool ok = b.len > 0 && rules_section(b, PLACED_INDEX, &at) > 8;

    if (ok)
        memcpy(&high, b.at + at + 16, 4);
    for (uint32_t i = 1; ok && i < high; i++) {
        memcpy(&born, b.at + at + 16 + 8 + 12ull * i + 8, 4);
        if (born == s->born[i])
            continue;
        ok = !s->alive[i] && s->range[i] == s->home
            && born == get_next(s->born[i]);
        s->turned[i] |= born == 1;
        s->born[i] = born;
        found++;
    }
    free(b.at);
    dropped += count;
    return ((ok && found == count) || kept_fail(t, "a reload drops %u ids, "
        "and %u have another generation", count, found));
}

/* The ids that the module holds for its next spawns. */
static uint32_t count_held(const placed_t *s)
{
    bridge_module_usage_row_t row = {};

    (void)bridge_module_usage(s->w.h.w, &row, 1);
    return ((uint32_t)row.entities);
}

/*
** A reload states another count of ids. The ids that the module holds past it
** are free again, each with its next generation.
*/
static bool try_reload(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    plan_t p = {};
    const uint32_t held = count_held(s);
    plan_module_t m = { .identity = ME, .file = "planned", .reload = true };

    plan_add(&p, "l 5");
    plan_add(&p, "s update - - -");
    s->spawns = 1 + rules_below(r, PLACED_LIST);
    m.spawns = s->spawns;
    if (plan_load(&s->w, &p, &m))
        return (kept_fail(t, "no reload: %s", plan_heard.error));
    return (drop(s, held > s->spawns ? held - s->spawns : 0, t));
}

/* Each second world has no index left that was never taken. */
static bool fill_world(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < 4 * s->entities
        && count_free(s, s->home); i++)
        ok = try_spawn(s, r, t);
    return (ok);
}

/* The usage counts each entity that is alive, and what the module holds. */
static bool judge_usage(const placed_t *s, rules_try_t *t)
{
    bridge_module_usage_row_t row = {};
    bridge_budget_t used = {};
    uint64_t alive = 0;

    for (uint32_t i = 1; i < s->entities; i++)
        alive += s->alive[i];
    if (bridge_usage(s->w.h.w, &used, nullptr)
        || bridge_module_usage(s->w.h.w, &row, 1) != 1)
        return (kept_fail(t, "no usage: %s", plan_heard.error));
    return (used.entities == row.entities + alive || kept_fail(t,
        "the usage is %llu entities, with %llu of the module and %llu alive",
        (unsigned long long)used.entities, (unsigned long long)row.entities,
        (unsigned long long)alive));
}

/* A destroy of some, or of all, gives each index its next generation. */
static bool try_destroy(placed_t *s, uint32_t of, rules_rng_t *r,
    rules_try_t *t)
{
    bridge_edit_t e[PLACED_MOST];
    uint32_t n = 0;

    for (uint32_t i = 1; i < s->entities; i++) {
        if (!s->alive[i] || rules_below(r, of))
            continue;
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0,
            (uint64_t)s->born[i] << 32 | i, nullptr };
        s->alive[i] = false;
        s->born[i] = get_next(s->born[i]);
        s->turned[i] |= s->born[i] == 1;
    }
    return (!bridge_write(s->w.h.w, ME, e, n) || kept_fail(t, "a destroy of "
        "%u entities changes nothing with one: %s", n, plan_heard.error));
}

/*
** The module finds each entity that is alive in the index, and no other id. It
** finds each entry that no entity had. One whose generation began again at 1 can
** look like that too. An entity that a module spawned shows there at the latest
** from the next barrier on.
*/
static bool try_phase(placed_t *s, rules_try_t *t)
{
    uint32_t want[2] = {};
    uint32_t got[2] = { UINT32_MAX, 0 };
    uint32_t unborn = UINT32_MAX;
    uint32_t new = 0;
    uint32_t turned = 0;

    for (uint32_t i = 1; i < s->entities; i++)
        if (!s->alive[i]) {
            new += s->born[i] == 1 && !s->turned[i];
            turned += s->born[i] == 1 && s->turned[i];
        } else {
            want[0]++;
            want[1] += (s->born[i] ^ i << 8) * 0x9e3779b1u;
        }
    for (uint32_t i = s->late ? 2 : 1; i; i--) {
        plan_forget();
        if (bridge_run_phase(s->w.h.w, "update"))
            return (kept_fail(t, "no phase: %s", plan_heard.error));
    }
    s->late = false;
    for (uint32_t i = 0; i < plan_heard.count; i++)
        if (!strcmp(plan_heard.r[i].text, "living"))
            memcpy(got, plan_heard.r[i].arg, sizeof(got));
        else if (!strcmp(plan_heard.r[i].text, "unborn"))
            unborn = plan_heard.r[i].arg[0];
    if (unborn < new || unborn > new + turned)
        return (kept_fail(t, "a module sees %u entries that no entity had, "
            "and there are %u, and %u that began again", unborn, new, turned));
    return (!memcmp(got, want, sizeof(got)) || kept_fail(t, "a module sees "
        "%u entities in the index, of sum %u, and %u are alive, of sum %u",
        got[0], got[1], want[0], want[1]));
}

/* The bytes of the index of so many entities, before the bits of them. */
static uint64_t count_bytes(uint32_t high)
{
    return (8 + (12ull * high + 7) / 8 * 8);
}

/*
** An image whose index ends 1 entity too soon, where a free one of a range
** was, or nothing if the index does not end so.
*/
static rules_bytes_t make_short(const placed_t *s, rules_bytes_t b)
{
    uint64_t at = 0;
    uint64_t len[2] = { rules_section(b, PLACED_INDEX, &at), 0 };
    uint8_t *body = b.at + at + 16;
    rules_bytes_t bad = {};
    uint32_t high;
    uint64_t bits;

    memcpy(&high, body, 4);
    high--;
    if (!s->range[high] || s->alive[high] || high % 64 == 0)
        return (bad);
    bad = (rules_bytes_t){ calloc(1, (size_t)b.len), b.len };
    if (!bad.at)
        return (bad);
    len[1] = count_bytes(high) + len[0] - count_bytes(high + 1);
    bad.len -= (int64_t)(len[0] - len[1]);
    memcpy(bad.at, b.at, (size_t)(at + 16 + 8 + 12ull * high));
    memcpy(bad.at + at + 16, &high, 4);
    memcpy(bad.at + at + 8, &len[1], 8);
    memcpy(bad.at + 24, &bad.len, 8);
    memcpy(bad.at + at + 16 + count_bytes(high), body + count_bytes(high + 1),
        (size_t)(b.at + b.len - body - count_bytes(high + 1)));
    memcpy(&bits, bad.at + at + 16 + count_bytes(high) + high / 64 * 8, 8);
    bits &= (1ull << high % 64) - 1;
    memcpy(bad.at + at + 16 + count_bytes(high) + high / 64 * 8, &bits, 8);
    return (bad);
}

/*
** The world takes its own image. It has no references, so their section is 4
** words of 0, and no other word is taken.
*/
static bool try_image(placed_t *s, rules_rng_t *r, rules_try_t *t)
{
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    const uint32_t word = rules_below(r, 4);
    rules_bytes_t bad;
    uint64_t at = 0;
    bool ok = b.len > 0 && rules_section(b, PLACED_REFS, &at) == 16;

    if (!ok)
        (void)kept_fail(t, "the references of the image are not 16 bytes");
    if (ok) {
        b.at[at + 16 + 4 * word] = 1;
        ok = bridge_apply_image(s->w.h.w, b.at, (uint64_t)b.len)
            || kept_fail(t, "a world with no references takes word %u",
                word);
        b.at[at + 16 + 4 * word] = 0;
        bad = make_short(s, b);
        ended += bad.at != nullptr;
        ok = ok && (!bad.at || bridge_apply_image(s->w.h.w, bad.at,
            (uint64_t)bad.len) || kept_fail(t, "the world takes an index "
            "that ends in a range"));
        free(bad.at);
        ok = ok && (!bridge_apply_image(s->w.h.w, b.at, (uint64_t)b.len)
            || kept_fail(t, "the world does not take its own image: %s",
                plan_heard.error));
    }
    free(b.at);
    return (ok);
}

/*
** A module that runs and spawns nothing keeps its ids, so a delta holds none of
** them, and an image holds each of 8 bytes. The delta tells so in 8 bytes more.
** An applied image would make each id a new one, so no phase goes back. The
** first phase can fill the ids that entities had before the destroy.
*/
static bool try_quiet(placed_t *s, rules_try_t *t)
{
    const uint32_t held = count_held(s);
    rules_bytes_t b[2];
    uint64_t len[2];
    uint32_t since;
    uint64_t at;
    bool ok;

    inputs_stay();
    ok = !bridge_run_phase(s->w.h.w, "update")
        && !bridge_run_phase(s->w.h.w, "update");
    since = (uint32_t)bridge_read_tick(s->w.h.w);
    ok = ok && !bridge_run_phase(s->w.h.w, "update");
    b[0] = rules_take(s->w.h.w, -1);
    b[1] = rules_take(s->w.h.w, since);
    ok = ok && b[0].len > 0 && b[1].len > 0;
    for (uint32_t i = 0; i < 2; i++) {
        len[i] = ok ? rules_section(b[i], PLACED_MODULES, &at) : 0;
        free(b[i].at);
    }
    return ((ok && len[0] + 8 == len[1] + 8ull * held) || kept_fail(t, "a module "
        "that took none of its %u ids has %llu bytes in an image and %llu in "
        "a delta", held, (unsigned long long)len[0],
        (unsigned long long)len[1]));
}

/*
** An image of before a reload that stated 1 id gives the module the ids back
** that it held. A spawn takes them all, and not 1 more, also if more are free.
*/
static bool try_back(placed_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = true, .spawns = 1 };
    const uint32_t held = count_held(s);
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    uint64_t ids[PLACED_LIST + 1] = {};
    plan_t p = {};
    bool ok;

    plan_add(&p, "l 5");
    plan_add(&p, "s update - - -");
    ok = b.len > 0 && !plan_load(&s->w, &p, &m)
        && !bridge_apply_image(s->w.h.w, b.at, (uint64_t)b.len)
        && count_held(s) == held
        && bridge_spawn(s->w.h.w, ME, ids, held + 1) == 1
        && !bridge_spawn(s->w.h.w, ME, ids, held);
    free(b.at);
    for (uint32_t i = 0; ok && i < held; i++)
        ok = s->range[(uint32_t)ids[i]] == s->home
            && ids[i] >> 32 == s->born[(uint32_t)ids[i]];
    more += held > 1 && count_free(s, s->home) > held;
    return (ok || kept_fail(t, "an image does not give a module its %u ids "
        "back: %s", held, plan_heard.error));
}

static void set_few(host_t *h, void *ud)
{
    const uint32_t *entities = ud;

    h->cfg.budget.entities = *entities;
}

/* A world of 1 module, which spawns until no id is left if it can spawn. */
static bool open_few(plan_world_t *w, int64_t spawns)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .spawns = spawns };
    uint64_t id;
    plan_t p = {};
    bool ok = !plan_open(w);

    plan_add(&p, "s update - - -");
    ok = ok && !plan_load(w, &p, &m);
    while (ok && spawns > 0 && !bridge_spawn(w->h.w, ME, &id, 1))
        continue;
    return (ok && !bridge_run_phase(w->h.w, "update"));
}

/*
** The first world is full, so its module is short of ids. A world whose module
** states no spawns takes its image, and both then run in the same way.
*/
static bool try_none(rules_rng_t *r, rules_try_t *t)
{
    uint32_t entities = 2 + rules_below(r, 70);
    plan_world_t w[2] = { { .wide = true, .set = set_few, .ud = &entities },
        { .wide = true, .set = set_few, .ud = &entities } };
    rules_bytes_t b[2] = {};
    bool ok = open_few(&w[0], 1) && open_few(&w[1], BRIDGE_NONE);

    if (ok)
        b[0] = rules_take(w[0].h.w, -1);
    ok = (ok && b[0].len > 0 && !bridge_apply_image(w[1].h.w, b[0].at,
        (uint64_t)b[0].len)) || kept_fail(t, "no full world of %u: %s",
            entities, plan_heard.error);
    free(b[0].at);
    for (uint32_t i = 0; i < 2; i++) {
        ok = ok && !bridge_run_phase(w[i].h.w, "update");
        b[i] = ok ? rules_take(w[i].h.w, -1) : (rules_bytes_t){};
    }
    ok = ok && ((b[0].len > 0 && b[0].len == b[1].len && !memcmp(b[0].at,
        b[1].at, (size_t)b[0].len)) || kept_fail(t, "a world of %u, whose "
        "module spawns nothing, goes another way than the one of its image",
        entities));
    free(b[0].at);
    free(b[1].at);
    plan_close(&w[1]);
    plan_close(&w[0]);
    return (ok);
}

/*
** The host places entities in the ranges, a module takes its own from the
** rest, and each index is free, held or alive, as the docs state it:
** docs/extern/bridge.h.md, *bridge_range_t* and from *bridge_spawn* on.
*/
bool rules_placed(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0xb5470917d2f7a3c1ull };
    static placed_t s;
    bool ok = true;

    plan_room.leaves = true;
    for (uint32_t i = 0; ok && i < 4; i++) {
        ok = open_world(&s, i < 2 ? PLACED_FEW : PLACED_MOST, &r, t)
            && judge_usage(&s, t)
            && (i % 2 || fill_world(&s, &r, t));
        for (uint32_t k = 0; ok && k < PLACED_STEPS; k++) {
            const uint32_t op = rules_below(&r, 12);

            plan_forget();
            ok = op < 2 ? try_in(&s, &r, t) : op < 4 ? try_at(&s, &r, t)
                : op < 7 ? try_spawn(&s, &r, t) : op < 8
                ? try_destroy(&s, 4, &r, t) : op < 9 ? try_image(&s, &r, t)
                : op < 10 ? try_reload(&s, &r, t) : try_phase(&s, t);
            ok = ok && judge_usage(&s, t);
        }
        plan_forget();
        ok = ok && try_destroy(&s, 1, &r, t) && (i < 3 || try_quiet(&s, t))
            && try_back(&s, t);
        plan_close(&s.w);
    }
    ok = ok && try_none(&r, t);
    rules_need("an image whose index ends in a range", ended);
    rules_need("an id that a reload drops", dropped);
    rules_need("a module with more ids than its config states", more);
    return (ok);
}
