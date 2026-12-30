/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** The batch of the messages of 1 call of the host has few bytes. A module
** sends messages of its types and of a type that it found as it goes. The batch
** holds each message that fits, in the order of the sends, and those of a type
** that went keep their bytes: docs/extern/bridge.h.md, *The messages*. The
** parts world and gaps send them from systems, with observers of each type.
*/
constexpr uint32_t POSTS_TYPES = 4;
constexpr uint32_t POSTS_STAYS = 1;
constexpr uint32_t POSTS_SENDS = 12;
constexpr uint32_t POSTS_LAYOUTS = 4;
constexpr uint32_t POSTS_END = 7;

static const char GOES[] = "pa:one@0.1.0";
static const char STAYS[] = "pb:two@0.1.0";
static const char *const NAMES[POSTS_TYPES] = { "pb:N", "pa:M0", "pa:M1",
    "pa:M2" };
static const uint32_t LAYOUT[POSTS_LAYOUTS] = { 0, 1, 2, 7 };

typedef struct {
    uint32_t type;
    uint32_t seed;
} posts_send_t;

typedef struct {
    plan_world_t w;
    int64_t room;
    uint32_t layout[POSTS_TYPES];
    posts_send_t sends[POSTS_SENDS];
    uint32_t count;
} posts_t;

/* What the batch holds after a call: the values of each type, in order. */
typedef struct {
    uint8_t values[POSTS_TYPES][POSTS_SENDS * PLAYED_SIZE];
    uint32_t count[POSTS_TYPES];
    uint32_t used;
    bool lost;
    bool fits;
} posts_batch_t;

static void set_batch(host_t *h, void *ud)
{
    const posts_t *s = ud;

    h->cfg.budget.messages = s->room;
}

/* A message takes 8 bytes and its value, rounded up to 8. */
static uint32_t count_bytes(const posts_t *s, uint32_t type)
{
    return (8 + (PLAYED[s->layout[type]].size + 7u) / 8 * 8);
}

/*
** The first message with a smaller one after it finds no room, and that smaller
** one ends at the last byte. Without such a pair, the room stays as drawn.
*/
static void draw_gap(posts_t *s)
{
    int64_t at = 0;

    for (uint32_t i = 0; i < s->count; i++) {
        const uint32_t size = count_bytes(s, s->sends[i].type);

        for (uint32_t j = i + 1; j < s->count; j++)
            if (count_bytes(s, s->sends[j].type) < size) {
                s->room = at + count_bytes(s, s->sends[j].type);
                return;
            }
        at += size;
    }
}

/*
** The found type has no layout in the plan, so its messages hold zeros. In way
** 1, a message ends at the last byte, and in way 2 a message has no room and a
** later one fits.
*/
static void draw(posts_t *s, rules_rng_t *r, uint32_t way)
{
    s->w = (plan_world_t){ .set = set_batch, .ud = s, .wide = true };
    s->room = 8 + rules_below(r, POSTS_SENDS * 16);
    for (uint32_t k = 0; k < POSTS_TYPES; k++)
        s->layout[k] = LAYOUT[rules_below(r, POSTS_LAYOUTS)];
    s->count = 1 + rules_below(r, POSTS_SENDS);
    for (uint32_t i = 0; i < s->count; i++)
        s->sends[i] = (posts_send_t){ rules_below(r, POSTS_TYPES),
            rules_below(r, 1000) };
    if (way == 2)
        draw_gap(s);
    if (way != 1)
        return;
    s->room = 0;
    for (uint32_t i = rules_below(r, s->count) + 1; i; i--)
        s->room += count_bytes(s, s->sends[i - 1].type);
}

static void plan_type(plan_t *p, const posts_t *s, uint32_t k)
{
    const played_layout_t *l = &PLAYED[s->layout[k]];

    plan_add(p, "t %u %u %u %u %s %s", (l->size ? BRIDGE_STRUCT : BRIDGE_TAG)
        + 128u * s->layout[k], BRIDGE_MESSAGE, l->size, l->align, NAMES[k],
        l->desc);
}

static void plan_sends(plan_t *p, const posts_t *s)
{
    char line[PLAN_LINE];
    int at = snprintf(line, sizeof(line), "c %u 1 ", POSTS_END);

    for (uint32_t i = 0; i < s->count; i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u,0,%u,%u",
            i ? "," : "", PLAYED_SEND, s->sends[i].type, s->sends[i].seed);
    plan_add(p, "%s", line);
}

static bool load_both(posts_t *s)
{
    const plan_module_t stays = { .identity = STAYS, .file = "planned-two" };
    const plan_module_t goes = { .identity = GOES, .file = "planned",
        .grants = NAMES, .grant_count = POSTS_STAYS, .failures = 1000 };
    plan_t p = {};
    plan_t q = {};

    plan_type(&q, s, 0);
    plan_add(&p, "f %s %u", NAMES[0], PLAYED[s->layout[0]].size
        + !PLAYED[s->layout[0]].size);
    for (uint32_t k = POSTS_STAYS; k < POSTS_TYPES; k++)
        plan_type(&p, s, k);
    plan_add(&p, "a 1 0,1,2,3");
    plan_sends(&p, s);
    return (!plan_open(&s->w) && !plan_load(&s->w, &q, &stays)
        && !plan_load(&s->w, &p, &goes));
}

/* One that does not fit is lost, and a smaller one after it can still fit. */
static void send_all(const posts_t *s, posts_batch_t *b)
{
    const uint64_t none = 0;

    *b = (posts_batch_t){};
    for (uint32_t i = 0; i < s->count; i++) {
        const posts_send_t *one = &s->sends[i];
        const played_layout_t *l = &PLAYED[s->layout[one->type]];
        const uint32_t size = count_bytes(s, one->type);

        if ((int64_t)b->used + size > s->room) {
            b->lost = true;
            continue;
        }
        b->fits |= b->lost;
        b->used += size;
        if (l->size)
            played_fill(b->values[one->type] + (size_t)l->size
                * b->count[one->type], l, one->type ? one->seed : 0, &none,
                1);
        b->count[one->type]++;
    }
}

/* The host reads the messages of each type that the world still has. */
static bool judge_batch(const posts_t *s, const posts_batch_t *b,
    uint32_t types, rules_try_t *t)
{
    static uint8_t got[sizeof(b->values[0])];
    bridge_budget_t used;

    for (uint32_t k = 0; k < types; k++) {
        const uint32_t size = PLAYED[s->layout[k]].size;
        const uint32_t len = b->count[k] * size;
        const int is = bridge_read_messages(s->w.h.w, plan_find_type(
            s->w.h.w, NAMES[k]), got, sizeof(got));

        if (is != (int)b->count[k] || memcmp(got, b->values[k], len))
            return (kept_fail(t, "the batch of %lld bytes has %d messages "
                "of '%s', and the model %u, or other values",
                (long long)s->room, is, NAMES[k], b->count[k]));
    }
    (void)bridge_usage(s->w.h.w, &used, nullptr);
    return (used.messages == b->used || kept_fail(t, "the batch uses %lld "
        "bytes, and the model says %u", (long long)used.messages, b->used));
}

/* The world takes its own image, whose batch names no type that went. */
static bool retake(const posts_t *s, rules_try_t *t)
{
    const rules_bytes_t b = rules_take(s->w.h.w, -1);
    const bool ok = b.len > 0 && !bridge_apply_image(s->w.h.w, b.at,
        (uint64_t)b.len);

    free(b.at);
    return (ok || kept_fail(t, "the world does not take its own image: %s",
        plan_heard.error));
}

/* The host sends a message of type k, with a value, as the module of it. */
static bool send_alone(const posts_t *s, uint32_t k, uint32_t types,
    rules_try_t *t)
{
    alignas(8) uint8_t value[PLAYED_SIZE] = {};
    const played_layout_t *l = &PLAYED[s->layout[k]];
    const uint64_t none = 0;
    const bridge_edit_t e = { BRIDGE_EDIT_SEND, plan_find_type(s->w.h.w,
        NAMES[k]), 0, l->size ? value : nullptr };
    posts_batch_t b = { .used = count_bytes(s, k) };

    if (b.used > s->room)
        return (true);
    if (l->size)
        played_fill(value, l, (uint32_t)t->seed + k + 1, &none, 1);
    memcpy(b.values[k], value, l->size);
    b.count[k] = 1;
    return ((!bridge_write(s->w.h.w, k ? GOES : STAYS, &e, 1) || kept_fail(t,
        "no send: %s", plan_heard.error)) && judge_batch(s, &b, types, t));
}

/*
** The messages of a type that goes keep their bytes, and no type has them. A
** module that hears a type goes too, and the type still gets messages. The
** host sends messages too, and each of them has its value.
*/
bool rules_posts(rules_try_t *t)
{
    static posts_t s;
    static uint32_t fits;
    static uint32_t left;
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    posts_batch_t b;
    bool ok;

    draw(&s, &r, rules_below(&r, 3));
    ok = (load_both(&s) && !bridge_run_phase(s.w.h.w, "update"))
        || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t k = 0; ok && k < POSTS_TYPES; k++)
        ok = send_alone(&s, k, POSTS_TYPES, t);
    ok = ok && (!bridge_unload(s.w.h.w, GOES) || kept_fail(t,
        "no unload: %s", plan_heard.error));
    send_all(&s, &b);
    ok = ok && judge_batch(&s, &b, POSTS_STAYS, t) && retake(&s, t)
        && judge_batch(&s, &b, POSTS_STAYS, t);
    ok = ok && send_alone(&s, 0, POSTS_STAYS, t);
    fits += b.fits;
    left += ok && b.count[0] && b.used > b.count[0] * 8;
    plan_close(&s.w);
    rules_need("a message that fits after one with no room", fits);
    rules_need("a message that stays beside one whose type went", left);
    return (ok);
}
