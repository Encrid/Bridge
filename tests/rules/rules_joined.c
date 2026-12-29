/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A server loads, reloads and unloads modules, so its types have ids that no
** new world gives them. A peer takes the seed of its image, loads the
** modules as the server lists them, and takes the image. In 1 of 2 seeds the
** tick of the server is near 2^32 then, so the frames pass it. A stamp older
** than 2^31 ticks compares as a new one, so only the other seeds judge that
** a round with no write lists no change. The peer follows
** by deltas, and a twin of the server from which nobody takes stays equal.
*/
constexpr uint32_t JOINED_MODULES = 3;
constexpr uint32_t JOINED_TYPES = 4;
constexpr uint32_t JOINED_ENTITIES = 6;
constexpr uint32_t JOINED_ALL = JOINED_MODULES * JOINED_TYPES;
constexpr uint32_t JOINED_STEPS = 9;
constexpr uint32_t JOINED_ROUNDS = 12;
constexpr uint64_t JOINED_HEAD = 40;
constexpr uint32_t JOINED_SPACE = 7;
constexpr uint32_t JOINED_FULL = 4;
constexpr uint32_t JOINED_FILLS = 16;

static const char *const ID[JOINED_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };

/* The types that each module states, as bits, and the places of them. */
typedef struct {
    plan_world_t w;
    uint32_t has[JOINED_MODULES];
    uint64_t ids[JOINED_ENTITIES];
    uint32_t share[JOINED_MODULES];
    bool aged;
    bool strange;
    uint32_t grown;
} joined_t;

static void state_share(bridge_module_config_t *c, void *ud)
{
    c->persistent = *(const uint32_t *)ud;
}

/*
** A type has 1 storage in each version of its module. A query names a type
** of the module that selects, so not the direct-indexed N2. A reload keeps
** the share, and its new instance writes none of it.
*/
static bool load(joined_t *s, uint32_t which, uint32_t types)
{
    static const char *const FILES[JOINED_MODULES] = { "planned",
        "planned-two", "planned-three" };
    static const uint32_t STORAGES[JOINED_TYPES] = { 1, 2, 4, 1 };
    const plan_module_t m = { .identity = ID[which], .file = FILES[which],
        .reload = s->has[which] != 0, .state = state_share,
        .ud = &s->share[which] };
    const uint32_t more = s->grown;
    const uint32_t lens[JOINED_TYPES] = { 1 + more, 1 + more, 1 + more,
        3 + more };
    plan_t p = {};

    for (uint32_t k = 0; s->strange && k < 3; k++)
        plan_add(&p, "t 1 %u 4 4 %.2s:S%u { uint32_t v; }", STORAGES[k],
            ID[which], k);
    for (uint32_t k = 0; k < JOINED_TYPES; k++)
        if (types >> k & 1)
            plan_add(&p, "t 1 %u %u 4 %.2s:N%u { uint32_t v[%u]; }",
                STORAGES[k], 4 * lens[k], ID[which], k, lens[k]);
    plan_add(&p, "t 1 1 8 4 %.2s:L { bridge_text_t name; }", ID[which]);
    plan_add(&p, "s update %u.1.1 - -", (types & 7) == 4);
    plan_add(&p, "o %u %u.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH,
        (types & 7) == 4);
    if (!m.reload)
        plan_add(&p, "m %u 1", s->share[which]);
    if (plan_load(&s->w, &p, &m))
        return (false);
    s->has[which] = types;
    return (true);
}

/* 1 to 4 types of a module, and never N2 alone. */
static uint32_t draw_types(rules_rng_t *r)
{
    const uint32_t types = 1 + rules_below(r, 15);

    return (types == 4 ? 5 : types);
}

/* Modules come and go while the world holds no entity. */
static bool live(joined_t *s, rules_rng_t *r)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < JOINED_STEPS; i++) {
        const uint32_t which = rules_below(r, JOINED_MODULES);

        if (s->has[which] && rules_below(r, 2)) {
            ok = !bridge_unload(s->w.h.w, ID[which]);
            s->has[which] = 0;
        } else
            ok = load(s, which, draw_types(r));
    }
    for (uint32_t i = 0; ok && i < JOINED_MODULES; i++)
        ok = s->has[i] || load(s, i, draw_types(r));
    ok = ok && !bridge_spawn(s->w.h.w, ID[0], s->ids, JOINED_ENTITIES);
    return (ok && !bridge_run_phase(s->w.h.w, "update"));
}

static bool open_server(joined_t *s, uint64_t seed, rules_try_t *t)
{
    rules_rng_t r = { seed };

    *s = (joined_t){ .w = { .wide = true, .roomy = true } };
    for (uint32_t i = 0; i < JOINED_MODULES; i++)
        s->share[i] = rules_below(&r, 2) ? 64 * (6 + rules_below(&r, 8))
            : 384 + rules_below(&r, 400);
    return ((!plan_open(&s->w) && live(s, &r)) || kept_fail(t,
        "no server: %s", plan_heard.r[0].text));
}

/*
** Attaches random types, or each type with all. A module writes only what it
** declares, so each one has a write of its own.
*/
static bool write_types(joined_t *s, rules_rng_t *r, bool all, uint32_t *changed)
{
    bridge_edit_t e[JOINED_ALL];
    uint32_t values[JOINED_ALL][3];
    char name[16];
    uint32_t n = 0;

    for (uint32_t k = 0; k < JOINED_ALL; k++) {
        if (n && k % JOINED_TYPES == 0) {
            if (bridge_write(s->w.h.w, ID[k / JOINED_TYPES - 1], e, n))
                return (false);
            n = 0;
        }
        if (!(s->has[k / JOINED_TYPES] >> k % JOINED_TYPES & 1)
            || (!all && rules_below(r, 4)))
            continue;
        snprintf(name, sizeof(name), "%.2s:N%u", ID[k / JOINED_TYPES],
            k % JOINED_TYPES);
        for (uint32_t i = 0; i < 3; i++)
            values[n][i] = (uint32_t)rules_next(r);
        e[n] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, name), s->ids[rules_below(r, JOINED_ENTITIES)],
            values[n] };
        *changed |= 1u << k;
        n++;
    }
    return (!n || !bridge_write(s->w.h.w, ID[JOINED_MODULES - 1], e, n));
}

/* Writes each type, and in 1 of 2 seeds takes the tick near its end. */
static bool age(joined_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t last = UINT32_MAX - rules_below(r, JOINED_ROUNDS);
    const uint32_t ticks[2] = { 0x7fff'ff00u, last };
    uint32_t changed = 0;

    s->aged = rules_below(r, 2) != 0;
    for (uint32_t i = 0; i < 2; i++) {
        if (!write_types(s, r, true, &changed)
            || bridge_run_phase(s->w.h.w, "update"))
            return (kept_fail(t, "no write: %s", plan_heard.error));
        if (s->aged && !kept_pass(&s->w, ticks[i], t))
            return (false);
    }
    return (true);
}

/* The hash of the rules is FNV-1a: its published values, as numbers. */
static bool judge_hash(rules_try_t *t)
{
    static const uint64_t KNOWN[3] = { 0xcbf29ce484222325ull,
        0xaf63dc4c8601ec8cull, 0x85944171f73967e8ull };
    static const char *const TEXTS[3] = { "", "a", "foobar" };
    bool ok = true;

    for (uint32_t i = 0; i < 3; i++)
        ok = ok && rules_hash((rules_bytes_t){ (uint8_t *)TEXTS[i],
            (int64_t)strlen(TEXTS[i]) }) == KNOWN[i];
    return (ok || kept_fail(t, "the hash of the rules is not FNV-1a"));
}

/* The header, the sections, their heads and the zeros between them. */
static bool judge_form(rules_bytes_t b, bridge_world_t *w, bool delta,
    rules_try_t *t)
{
    const uint64_t head = delta ? 56 : JOINED_HEAD;
    uint64_t at = head;
    uint64_t sum = 0;
    uint32_t word[4] = {};
    uint64_t len;
    bool ok = b.len > (int64_t)head && !memcmp(b.at, "BRIDGIMG", 8);

    if (ok)
        memcpy(word, b.at + 8, 16);
    ok = ok && word[0] == 1 && word[1] == 1u + delta && word[2]
        == (uint32_t)bridge_read_tick(w) && word[3] == RULES_SECTIONS;
    for (uint32_t i = 0; ok && i < RULES_SECTIONS; i++) {
        memcpy(word, b.at + at, 8);
        memcpy(&len, b.at + at + 8, 8);
        ok = word[0] == i + 1 && !word[1] && at + 16 + len
            <= (uint64_t)b.len;
        for (at += 16 + len; ok && at % 8; at++)
            ok = !b.at[at];
    }
    if (!ok || at != (uint64_t)b.len)
        return (kept_fail(t, "an image has not the stated form at %llu",
            (unsigned long long)at));
    if (delta)
        return (true);
    ok = !bridge_checksum(w, &sum) && sum == rules_hash((rules_bytes_t){
        b.at + JOINED_HEAD, b.len - (int64_t)JOINED_HEAD });
    return (ok || kept_fail(t, "the checksum is not that of the image"));
}

/*
** A run writes the first bytes of a share and at most 3 more, so a delta holds
** the pieces of 64 bytes that they are in, and not the shares.
*/
static bool judge_space(rules_bytes_t delta, bridge_world_t *w,
    rules_try_t *t)
{
    rules_bytes_t whole = rules_take(w, -1);
    uint64_t at;
    const uint64_t all = rules_section(whole, JOINED_SPACE, &at);
    const uint64_t part = rules_section(delta, JOINED_SPACE, &at);

    free(whole.at);
    return (part < all || kept_fail(t, "a delta has %llu bytes of space, and "
        "the image %llu", (unsigned long long)part, (unsigned long long)all));
}

/* An apply runs no module, and takes the ticks of the image. */
static bool carry(joined_t *a, joined_t *b, int64_t since, rules_try_t *t)
{
    rules_bytes_t image = rules_take(a->w.h.w, since);
    bool ok = judge_hash(t) && judge_form(image, a->w.h.w, since >= 0, t);
    uint32_t heard;

    if (since >= 0 && !a->aged)
        ok = ok && judge_space(image, a->w.h.w, t);
    free(image.at);
    plan_forget();
    ok = ok && kept_carry(&a->w, &b->w, since, t);
    heard = plan_heard.count;
    if (ok && heard)
        ok = kept_fail(t, "an apply gives %u lines", heard);
    if (ok && bridge_read_tick(a->w.h.w) != bridge_read_tick(b->w.h.w))
        ok = kept_fail(t, "an apply gives another tick");
    return (ok);
}

static void set_full(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.types = JOINED_FULL * JOINED_FILLS;
}

/* Loads modules until the world has as many types as its budget holds. */
static bool fill_types(plan_world_t *w)
{
    static const char *const FILES[JOINED_FULL] = { "planned",
        "planned-two", "planned-three", "planned-four" };
    static const char *const IDS[JOINED_FULL] = { "pa:one@0.1.0",
        "pb:two@0.1.0", "pc:three@0.1.0", "pd:four@0.1.0" };
    bool ok = true;

    for (uint32_t i = 0; ok && i < JOINED_FULL; i++) {
        const plan_module_t m = { .identity = IDS[i], .file = FILES[i] };
        plan_t p = {};

        for (uint32_t k = 0; k < JOINED_FILLS; k++)
            plan_add(&p, "t 1 1 4 4 %.2s:F%u { uint32_t v; }", IDS[i], k);
        ok = !plan_load(w, &p, &m);
    }
    return (ok && bridge_count_types(w->h.w)
        == (int)(JOINED_FULL * JOINED_FILLS));
}

/* 1 entity has each type of the world, so its table has all columns. */
static bool give_all(plan_world_t *w)
{
    static const char *const IDS[JOINED_FULL] = { "pa:one@0.1.0",
        "pb:two@0.1.0", "pc:three@0.1.0", "pd:four@0.1.0" };
    static const uint32_t VALUE = 7;
    bridge_edit_t e[JOINED_FILLS];
    char name[16];
    uint64_t id;
    bool ok = !bridge_spawn(w->h.w, IDS[0], &id, 1);

    for (uint32_t i = 0; ok && i < JOINED_FULL; i++) {
        for (uint32_t k = 0; k < JOINED_FILLS; k++) {
            snprintf(name, sizeof(name), "%.2s:F%u", IDS[i], k);
            e[k] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
                name), id, &VALUE };
        }
        ok = !bridge_write(w->h.w, IDS[i], e, JOINED_FILLS);
    }
    return (ok);
}

/*
** A world with all the types of its budget seeds a peer of that budget. The 64
** types are of the plans, so no types come before them.
*/
static bool judge_full(rules_try_t *t)
{
    static plan_world_t w[2];
    const bool far = plan_room.far;
    rules_bytes_t image = {};
    bool ok = true;

    plan_room.far = false;

    for (uint32_t i = 0; ok && i < 2; i++) {
        w[i] = (plan_world_t){ .wide = true, .set = set_full };
        ok = !plan_open(&w[i]) && (!i || !bridge_seed_image(w[i].h.w,
            image.at, (uint64_t)image.len)) && fill_types(&w[i]);
        if (ok && !i)
            image = rules_take(w[i].h.w, -1);
    }
    free(image.at);
    ok = (ok && give_all(&w[0])) || kept_fail(t, "no seed of a full world: %s",
        plan_heard.error);
    ok = ok && kept_carry(&w[0], &w[1], -1, t);
    plan_close(&w[1]);
    plan_close(&w[0]);
    plan_room.far = far;
    return (ok);
}

/* The modules in the order of the server, after the seed of its image. */
static bool join(joined_t *a, joined_t *b, bool seeds, rules_try_t *t)
{
    bridge_module_info_t m[JOINED_MODULES];
    rules_bytes_t image = rules_take(a->w.h.w, -1);
    bool ok;

    *b = (joined_t){ .w = { .wide = true, .roomy = true } };
    memcpy(b->share, a->share, sizeof(b->share));
    ok = !(seeds ? plan_open_seeded(&b->w) : plan_open(&b->w));
    plan_forget();
    ok = ok && (!seeds || !bridge_seed_image(b->w.h.w, image.at,
        (uint64_t)image.len));
    free(image.at);
    if (ok && plan_heard.count)
        return (kept_fail(t, "a seed gives %u lines: %s", plan_heard.count,
            plan_heard.error));
    if (!ok || bridge_list_modules(a->w.h.w, m, JOINED_MODULES)
        != (int)JOINED_MODULES)
        return (kept_fail(t, "no seed: %s", plan_heard.error));
    for (uint32_t i = 0; ok && i < JOINED_MODULES; i++)
        for (uint32_t k = 0; ok && k < JOINED_MODULES; k++)
            if (!strcmp(m[i].identity, ID[k]))
                ok = load(b, k, a->has[k]);
    if (!ok)
        return (kept_fail(t, "no peer: %s", plan_heard.error));
    return (carry(a, b, -1, t));
}

/* Type i of module which, first the 3 strange ones, or false if it has none. */
static bool name_type(const joined_t *s, uint32_t which, uint32_t i,
    char name[16])
{
    (void)snprintf(name, 16, "%.2s:%c%u", ID[which], i < 3 ? 'S' : 'N',
        i < 3 ? i : i - 3);
    return (s->has[which] && (i < 3 || s->has[which] >> (i - 3) & 1));
}

/*
** Gives the entity a value of each type of a module, if gives, and reads it
** back. So no 2 types are in 1 place.
*/
static bool judge_types(const joined_t *s, uint32_t which, bool gives,
    rules_try_t *t)
{
    char name[16];
    uint32_t v[4];

    for (uint32_t i = 0; i < 2 * 7; i++) {
        const uint32_t want = 7 * which + i % 7 + 1;
        const uint32_t value[4] = { want, want, want, want };
        bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, s->ids[0], value };

        if (!name_type(s, which, i % 7, name))
            continue;
        e.type = plan_find_type(s->w.h.w, name);
        if (i < 7) {
            if (gives && bridge_write(s->w.h.w, ID[which], &e, 1))
                return (kept_fail(t, "no write: %s", plan_heard.error));
            continue;
        }
        v[0] = 0;
        (void)bridge_read_value(s->w.h.w, e.id, e.type, (bridge_buffer_t){ v,
            sizeof(v) });
        if (v[0] != want)
            return (kept_fail(t, "type %s has the value %u, and it got %u",
                name, v[0], want));
    }
    return (true);
}

/*
** A peer whose modules state types that the seed does not know loads too:
** such a type can take the id of a seeded one, which then has another id.
** Then each module gets types of other sizes, while the old ones are there,
** and each type keeps its value.
*/
static bool load_strange(const joined_t *a, rules_try_t *t)
{
    static joined_t s;
    rules_bytes_t image = rules_take(a->w.h.w, -1);
    bool ok;

    s = (joined_t){ .w = { .wide = true, .roomy = true }, .strange = true };
    memcpy(s.share, a->share, sizeof(s.share));
    ok = !plan_open_seeded(&s.w) && !bridge_seed_image(s.w.h.w, image.at,
        (uint64_t)image.len);
    free(image.at);
    for (uint32_t i = 0; ok && i < 2 * JOINED_MODULES; i++) {
        s.grown = i / JOINED_MODULES;
        ok = load(&s, i % JOINED_MODULES, a->has[i % JOINED_MODULES])
            && (i || !bridge_spawn(s.w.h.w, ID[0], s.ids, 1));
        for (uint32_t k = 0; ok && k < JOINED_MODULES; k++)
            ok = judge_types(&s, k, k == i, t);
    }
    ok = ok && !bridge_run_phase(s.w.h.w, "update");
    if (!ok && !t->why[0])
        (void)kept_fail(t, "a peer with more types does not work: %s",
            plan_heard.error);
    plan_close(&s.w);
    return (ok);
}

static void set_small(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.sparse_sets = 2;
    h->cfg.budget.direct_indexed = 2;
}

/*
** A peer with room for 1 module only seeds, and loads module which. The place
** that the server gave a type can be past its rooms, and the type works.
*/
static bool load_small(const joined_t *a, uint32_t which, rules_try_t *t)
{
    static joined_t s;
    rules_bytes_t image = rules_take(a->w.h.w, -1);
    bool ok;

    s = (joined_t){ .w = { .wide = true, .roomy = true, .set = set_small },
        .strange = true };
    memcpy(s.share, a->share, sizeof(s.share));
    ok = !plan_open_seeded(&s.w) && !bridge_seed_image(s.w.h.w, image.at,
        (uint64_t)image.len) && load(&s, which, a->has[which])
        && !bridge_spawn(s.w.h.w, ID[which], s.ids, 1);
    free(image.at);
    ok = ok || kept_fail(t, "a small peer does not load: %s",
        plan_heard.error);
    ok = ok && judge_types(&s, which, true, t);
    plan_close(&s.w);
    return (ok);
}

/*
** The columns that changed are those that the host wrote, with those that
** an attach moved. A round with no write changes none. The
** direct-indexed N2 comes at each call, so it does not count.
*/
static bool judge_changes(joined_t *a, uint32_t since, uint32_t changed,
    rules_try_t *t)
{
    static bridge_changed_t out[256];
    const int n = bridge_read_changes(a->w.h.w, since, out, 256);
    const bool full = n > 256;
    char name[16];
    int real = n;

    for (uint32_t i = 0; i < JOINED_MODULES; i++)
        real -= a->has[i] >> 2 & 1;
    if (full || (!a->aged && (real > 0) != ((changed & ~0x444u) != 0)))
        return (kept_fail(t, "%d changes since %u, after writes of %x", real,
            since, changed));
    for (uint32_t k = 0; k < JOINED_ALL; k++) {
        uint32_t type;
        int i = 0;

        snprintf(name, sizeof(name), "%.2s:N%u", ID[k / JOINED_TYPES],
            k % JOINED_TYPES);
        type = plan_find_type(a->w.h.w, name);
        while (i < n && i < 256 && out[i].type != type)
            i++;
        if (changed >> k & 1 && i == n)
            return (kept_fail(t, "no change of %s since %u", name, since));
    }
    return (true);
}

/*
** The peer runs as the server does. Its types are in the places of the server
** now, and a module of a plan sees each of them there. Such a module keeps the
** place of its share in its own memory, which no image has. So the peer writes
** another share than the server: the space is not compared.
*/
static bool run_peer(joined_t s[3], rules_try_t *t)
{
    rules_bytes_t own[2] = {};
    bool ok = carry(&s[0], &s[1], -1, t);

    for (uint32_t i = 0; ok && i < 2; i++) {
        ok = !bridge_run_phase(s[i].w.h.w, "update") || kept_fail(t,
            "world %u does not run: %s", i, plan_heard.error);
        own[i] = rules_take(s[i].w.h.w, -1);
    }
    for (uint32_t id = 0; ok && id < RULES_SECTIONS; id++)
        ok = id == JOINED_SPACE || rules_same_section(own[0], own[1], id)
            || kept_fail(t, "a peer that runs has another section %u than its "
                "server", id + 1);
    free(own[0].at);
    free(own[1].at);
    return (ok);
}

static bool follow(joined_t s[3], rules_rng_t *r, rules_try_t *t)
{
    rules_bytes_t own[2];
    int64_t since = bridge_read_tick(s[0].w.h.w);
    bool ok = true;

    for (uint32_t i = 0; ok && i < JOINED_ROUNDS; i++) {
        const uint64_t draw = rules_next(r);
        const bool idle = rules_below(r, 4) == 0;
        uint32_t changed = 0;

        for (uint32_t k = 0; ok && k < 2; k++) {
            rules_rng_t same = { draw };

            changed = 0;
            ok = (idle || write_types(&s[2 * k], &same, false,
                &changed))
                && !bridge_run_phase(s[2 * k].w.h.w, "update");
        }
        if (!ok)
            return (kept_fail(t, "no round: %s", plan_heard.error));
        ok = judge_changes(&s[0], (uint32_t)since, changed, t);
        if (!ok || bridge_read_tick(s[0].w.h.w) == since)
            continue;
        ok = carry(&s[0], &s[1], since, t);
        since = bridge_read_tick(s[0].w.h.w);
    }
    own[0] = rules_take(s[0].w.h.w, -1);
    own[1] = rules_take(s[2].w.h.w, -1);
    ok = ok && rules_same(own[0], own[1], t, "a twin that no one takes from");
    free(own[0].at);
    free(own[1].at);
    return (ok && run_peer(s, t));
}

bool rules_joined(rules_try_t *t)
{
    static joined_t s[3];
    const uint64_t draw = t->seed * 0x9e3779b97f4a7c15ull;
    const bool seeds = !t->flag || strcmp(t->flag, "unseeded");
    rules_rng_t r = { draw + 1 };
    bool ok = true;

    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    memset(s, 0, sizeof(s));
    plan_room.leaves = true;
    ok = judge_full(t);
    for (uint32_t i = 0; ok && i < 3; i += 2) {
        r.state = draw + 1;
        ok = open_server(&s[i], draw, t) && age(&s[i], &r, t);
    }
    for (uint32_t i = 0; ok && i < JOINED_MODULES; i++)
        ok = load_small(&s[0], i, t);
    ok = ok && load_strange(&s[0], t) && join(&s[0], &s[1], seeds, t)
        && follow(s, &r, t);
    for (uint32_t i = 0; i < 3; i++)
        plan_close(&s[i].w);
    printf("joined: seed %llu: the last tick is %s\n",
        (unsigned long long)t->seed, !ok ? "not judged" : s[0].aged
        ? "past 2^32" : "small");
    return (ok);
}
