/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/*
** A system writes a drawn count in the head of each list, also one that is
** more than the room. The host then reads as many items as the room holds, at
** most, and the peer that takes the image does too: docs/extern/bridge.h.md,
** *bridge_read_list*. The system also changes an item in place, and the host
** writes a list 2 times between 2 deltas. The peer is the same after each.
*/
constexpr uint32_t COUNTED_IDS = 6;
constexpr uint32_t COUNTED_ITEMS = 24;
constexpr uint32_t COUNTED_DELTAS = 4;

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

/* The list has 4 items in the row, or none. */
static bool open_world(counted_t *s, uint32_t i, bool row, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
        : "planned" };
    plan_t p = {};

    s->w[i] = (plan_world_t){ .wide = true, .set = set_counted };
    plan_add(&p, row ? "t 1 1 12 4 %s { struct { bridge_items_t head; "
        "uint8_t items[4]; } s; }" : "t 1 1 8 4 %s { bridge_text_t s; }",
        NAME);
    plan_add(&p, "t 1 %u 8 4 %s { bridge_text_t s; }",
        (uint32_t)BRIDGE_SINGLETON, LONE);
    plan_add(&p, "s update 0.2.1 - -");
    plan_add(&p, "w 0 %u %u", s->count, 1 + row);
    return ((!plan_open(&s->w[i]) && !plan_load(&s->w[i], &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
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
        ok = open_world(&s, 0, row, t) && open_world(&s, 1, row, t)
            && fill(&s, row, &r, t);
        ok = ok && (!bridge_run_phase(s.w[0].h.w, "update")
            || kept_fail(t, "no phase: %s", plan_heard.error))
            && judge(&s, 0, t) && kept_carry(&s.w[0], &s.w[1], -1, t)
            && judge(&s, 1, t) && follow(&s, &r, t) && judge(&s, 1, t);
        for (uint32_t i = 0; i < 2; i++)
            plan_close(&s.w[i]);
    }
    return (ok);
}
