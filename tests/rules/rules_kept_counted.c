/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** A system writes a drawn count in the head of each list, also one that is
** more than the room. The host then reads as many items as the room holds, at
** most, and the peer that takes the image does too: docs/extern/bridge.h.md,
** *bridge_read_list*. The system also changes an item in place, and the host
** writes a list 2 times between 2 deltas. The peer is the same after each. So
** it is when a reload gave the type of the lists a new field, and nothing but
** items in place changed since.
**
** The system also writes at most 4 places of a share of COUNTED_SHARE bytes. A
** reload takes as many bytes more.
*/
constexpr uint32_t COUNTED_IDS = 6;
constexpr uint32_t COUNTED_ITEMS = 256;
constexpr uint32_t COUNTED_DELTAS = 4;
constexpr uint32_t COUNTED_SHARE = 1024;

static const char ME[] = "pa:one@0.1.0";
static const char NAME[] = "pa:List";
static const char LONE[] = "pa:Lone";

typedef struct {
    plan_world_t w[2];
    uint64_t ids[COUNTED_IDS];
    uint32_t room[COUNTED_IDS];
    uint32_t count;
} counted_t;

static void set_counted(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.track_changes = BRIDGE_TRUE;
}

static void state_share(bridge_module_config_t *c, void *ud)
{
    c->persistent = *(const uint32_t *)ud;
}

static void close_pair(counted_t *s)
{
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&s->w[i]);
}

/* The 2 worlds load the same module, or load it again, or stay empty. */
static bool load_pair(counted_t *s, const plan_t *p, bool reload,
    rules_try_t *t)
{
    static const char *const FILES[2] = { "planned", "planned-two" };
    uint32_t share = reload ? 2 * COUNTED_SHARE : COUNTED_SHARE;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        const plan_module_t m = { .identity = ME, .file = FILES[i],
            .reload = reload, .state = state_share, .ud = &share };

        if (!reload)
            s->w[i] = (plan_world_t){ .wide = true, .set = set_counted };
        ok = (reload || !plan_open(&s->w[i]))
            && (!p || !plan_load(&s->w[i], p, &m));
    }
    return (ok || kept_fail(t, "no pair of worlds: %s", plan_heard.error));
}

/* The list has 4 items in the row, or none. A reload adds a field after it. */
static bool load(counted_t *s, bool row, bool reload, rules_try_t *t)
{
    plan_t p = {};

    plan_add(&p, "t 1 1 %u 4 %s { %s s; %s}", (row ? 12u : 8u) + 4u * reload,
        NAME, row ? "struct { bridge_items_t head; uint8_t items[4]; }"
        : "bridge_text_t", reload ? "uint32_t z; " : "");
    plan_add(&p, "t 1 %u 8 4 %s { bridge_text_t s; }",
        (uint32_t)BRIDGE_SINGLETON, LONE);
    plan_add(&p, "s update 0.2.1 - -");
    plan_add(&p, "m %u 1", COUNTED_SHARE);
    plan_add(&p, "w 0 %u %u", s->count, 1 + row);
    return (load_pair(s, &p, reload, t));
}

static int64_t read_list(const counted_t *s, uint32_t i, uint32_t k,
    uint32_t *room)
{
    const void *at = nullptr;
    bridge_world_t *w = s->w[i].h.w;

    return (bridge_read_list(w, (bridge_list_ref_t){ s->ids[k],
        plan_find_type(w, NAME), 0 }, &at, room));
}

static bool fill(counted_t *s, bool row, rules_rng_t *r, rules_try_t *t)
{
    alignas(8) uint8_t value[12 + COUNTED_ITEMS] = {};
    uint32_t head[2] = { row ? 12 : 8 };
    bridge_edit_t e;
    bool ok = !bridge_spawn(s->w[0].h.w, ME, s->ids, COUNTED_IDS);

    for (uint32_t k = 0; ok && k < COUNTED_IDS; k++) {
        head[1] = rules_below(r, COUNTED_ITEMS + 1);
        memcpy(value, head, sizeof(head));
        e = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w[0].h.w,
            NAME), s->ids[k], value };
        ok = !bridge_write(s->w[0].h.w, ME, &e, 1)
            && read_list(s, 0, k, &s->room[k]) == head[1]
            && s->room[k] >= head[1];
    }
    return (ok || kept_fail(t, "no list: %s", plan_heard.error));
}

static bool judge(const counted_t *s, uint32_t i, rules_try_t *t)
{
    uint32_t room;
    uint32_t want;
    const void *at;
    int64_t n;

    for (uint32_t k = 0; k < COUNTED_IDS; k++) {
        if (bridge_read_list(s->w[i].h.w, (bridge_list_ref_t){ s->ids[k],
            plan_find_type(s->w[i].h.w, NAME), 4 }, &at, nullptr) != -1)
            return (kept_fail(t, "a field that is no list is read"));
        room = 0;
        n = read_list(s, i, k, &room);
        want = s->count < s->room[k] ? s->count : s->room[k];
        if (n != want || room != s->room[k])
            return (kept_fail(t, "world %u: the count %u in a room of %u "
                "reads as %lld in %u", i, s->count, s->room[k], (long long)n,
                room));
    }
    return (true);
}

/* The singleton takes a list of drawn bytes, 2 times. */
static bool write_lone(const counted_t *s, uint32_t count, rules_rng_t *r,
    rules_try_t *t)
{
    alignas(8) uint8_t value[8 + COUNTED_ITEMS] = {};
    const uint32_t head[2] = { 8, count };
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(
        s->w[0].h.w, LONE), 0, value };
    bool ok = true;

    memcpy(value, head, sizeof(head));
    for (uint32_t i = 0; ok && i < 2; i++) {
        value[8 + rules_below(r, count)] = (uint8_t)rules_next(r);
        ok = !bridge_write(s->w[0].h.w, ME, &e, 1);
    }
    return (ok || kept_fail(t, "no write: %s", plan_heard.error));
}

/* The peer takes each delta, and has the bytes of the first world. */
static bool follow(counted_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t count = 1 + rules_below(r, COUNTED_ITEMS);
    int64_t since;
    bool ok = true;

    for (uint32_t i = 0; ok && i < COUNTED_DELTAS; i++) {
        since = (int64_t)bridge_read_tick(s->w[0].h.w);
        ok = write_lone(s, count, r, t)
            && (!bridge_run_phase(s->w[0].h.w, "update")
            || kept_fail(t, "no phase: %s", plan_heard.error))
            && kept_carry(&s->w[0], &s->w[1], since, t);
    }
    return (ok);
}

/* Both worlds reload, and then only the system changes the lists. */
static bool follow_reload(counted_t *s, bool row, rules_try_t *t)
{
    int64_t since;
    bool ok = load(s, row, true, t) && kept_carry(&s->w[0], &s->w[1], -1, t);
    for (uint32_t i = 0; ok && i < COUNTED_DELTAS; i++) {
        since = (int64_t)bridge_read_tick(s->w[0].h.w);
        ok = (!bridge_run_phase(s->w[0].h.w, "update")
            || kept_fail(t, "no phase: %s", plan_heard.error))
            && kept_carry(&s->w[0], &s->w[1], since, t);
    }
    return (ok && judge(s, 1, t));
}

/* The settings of a module are its singleton. The module may come again. */
static bool load_set(plan_world_t *w, uint32_t times, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .config = "pa:Set" };
    plan_t p = {};
    bool ok = true;

    plan_add(&p, "t 1 %u 28 4 pa:Set { bridge_text_t plan[3]; uint32_t v; }",
        (uint32_t)BRIDGE_SINGLETON);
    plan_add(&p, "s update 0.2.3 - -");
    plan_add(&p, "w 24 0 1");
    for (uint32_t i = 0; ok && i < times; i++)
        ok = !plan_load(w, &p, &m) && (i + 1 == times
            || !bridge_unload(w->h.w, ME));
    return (ok || kept_fail(t, "no settings: %s", plan_heard.error));
}

/*
** A system changes the text of its settings in place. Then the module goes and
** comes 2 times, so the text has its first bytes, and lies in the block that it
** had. The peer takes the delta.
*/
static bool set_again(counted_t *s, rules_try_t *t)
{
    bool ok = load_pair(s, nullptr, false, t) && load_set(&s->w[0], 1, t)
        && load_set(&s->w[1], 1, t);

    ok = ok && !bridge_run_phase(s->w[0].h.w, "update")
        && kept_carry(&s->w[0], &s->w[1], -1, t);
    for (uint32_t i = 1; ok && i < COUNTED_DELTAS; i++) {
        const int64_t since = (int64_t)bridge_read_tick(s->w[0].h.w);

        ok = !bridge_unload(s->w[0].h.w, ME) && load_set(&s->w[0], i, t)
            && kept_carry(&s->w[0], &s->w[1], since, t);
    }
    close_pair(s);
    return (ok);
}

/* Both worlds have the value that the runs of the system made. */
static bool judge_cell(const counted_t *s, const bridge_edit_t *e,
    uint32_t want, rules_try_t *t)
{
    uint32_t is[2] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++)
        ok = bridge_read_value(s->w[i].h.w, e->id, e->type,
            (bridge_buffer_t){ &is[i], sizeof(is[i]) }) == 1;
    return ((ok && is[0] == want && is[1] == want) || kept_fail(t, "the cell "
        "is %u, and %u in the peer, not %u: %s", is[0], is[1], want,
        plan_heard.error));
}

/*
** The only component of a world is direct-indexed, so the world has no table,
** and the query of a system walks none. The system still reaches the value of
** an entity by its id. Each run flips 1 bit of it, and the peer takes that.
*/
static bool follow_cell(counted_t *s, rules_try_t *t)
{
    static const uint32_t value = 8;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &value };
    plan_t p = {};
    int64_t since = -1;
    bool ok;

    plan_add(&p, "t 1 %u 4 4 pa:Cell { uint32_t v; }",
        (uint32_t)BRIDGE_DIRECT_INDEXED);
    plan_add(&p, "s update 0.2.3 - -");
    plan_add(&p, "w 0 0 1");
    ok = load_pair(s, &p, false, t);
    e.type = plan_find_type(s->w[0].h.w, "pa:Cell");
    ok = (ok && !bridge_spawn(s->w[0].h.w, ME, &e.id, 1)
        && !bridge_write(s->w[0].h.w, ME, &e, 1)
        && !bridge_list_tables(s->w[0].h.w, nullptr, 0))
        || kept_fail(t, "no cell: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < COUNTED_DELTAS; i++) {
        ok = kept_carry(&s->w[0], &s->w[1], since, t)
            && judge_cell(s, &e, value ^ (i & 1), t);
        since = (int64_t)bridge_read_tick(s->w[0].h.w);
        ok = ok && !bridge_run_phase(s->w[0].h.w, "update");
    }
    close_pair(s);
    return (ok);
}

/*
** A module resizes a list to 0 and back, and no delta lies between. The list
** then has the block that it had, and its items are 0 in it: the peer takes
** them too.
*/
static bool follow_resize(counted_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t LAYOUT = 6;
    uint32_t seed = 1 + rules_below(r, 5000);
    plan_t p = {};
    int64_t since = 0;
    bool ok;

    while (played_count(&PLAYED[LAYOUT], seed) < 2)
        seed++;
    plan_add(&p, "t %u 1 16 8 pa:Text { uint64_t a; bridge_text_t t; }",
        1 + 128 * LAYOUT);
    plan_add(&p, "a 1 0");
    plan_add(&p, "c 0 1 %u,0,0,1,%u,1,0,%u", (uint32_t)PLAYED_SPAWN,
        (uint32_t)PLAYED_ATTACH, seed);
    plan_add(&p, "c 0 2 %u,1,0,0", (uint32_t)PLAYED_RESIZE);
    plan_add(&p, "c 0 3 %u,1,0,%u", (uint32_t)PLAYED_RESIZE,
        played_count(&PLAYED[LAYOUT], seed));
    ok = load_pair(s, &p, false, t);
    for (uint32_t i = 0; ok && i < 3; i++) {
        ok = !bridge_run_phase(s->w[0].h.w, "update")
            && (i || kept_carry(&s->w[0], &s->w[1], -1, t));
        since = i ? since : (int64_t)bridge_read_tick(s->w[0].h.w);
    }
    ok = (ok && kept_carry(&s->w[0], &s->w[1], since, t))
        || kept_fail(t, "no resize: %s", plan_heard.error);
    close_pair(s);
    return (ok);
}

bool rules_counted(rules_try_t *t)
{
    static counted_t s;
    rules_rng_t r = { t->seed ^ 0x152fecd8f70e5939ull };
    bool row;
    bool ok = true;

    for (uint32_t n = 0; ok && n < 4; n++) {
        row = n % 2 != 0;
        s = (counted_t){ .count = n / 2 ? rules_below(&r, 2 * COUNTED_ITEMS)
            : (uint32_t)rules_next(&r) };
        ok = load(&s, row, false, t) && fill(&s, row, &r, t);
        ok = ok && (!bridge_run_phase(s.w[0].h.w, "update")
            || kept_fail(t, "no phase: %s", plan_heard.error))
            && judge(&s, 0, t) && kept_carry(&s.w[0], &s.w[1], -1, t)
            && judge(&s, 1, t) && follow(&s, &r, t) && judge(&s, 1, t)
            && follow_reload(&s, row, t);
        close_pair(&s);
    }
    return (ok && set_again(&s, t) && follow_cell(&s, t)
        && follow_resize(&s, &r, t));
}
