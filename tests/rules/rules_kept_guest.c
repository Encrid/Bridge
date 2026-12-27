/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_model.h"

/*
** A world goes on, and a guest starts from its image at a frame that the seed
** draws, with changes that wait. Both make the same calls from there on. At
** each barrier the image, what changed in the frame and the checksum are the
** same. Only the first delta of the guest is longer, since its marks are new:
** a third world takes it, and is the same. Half of the calls are of lists, so
** most of these lie in the heap, and go and grow where others lay before.
*/
constexpr uint32_t GUEST_FRAMES = 6;
constexpr uint32_t GUEST_ACTORS = 3;
constexpr uint32_t GUEST_CALLS = 6;
constexpr uint32_t GUEST_LINE = 24;

static const plan_module_t MODULE = { .identity = "pa:one@0.1.0",
    .file = "planned", .failures = BRIDGE_NO_LIMIT };

typedef struct {
    rules_bytes_t image[GUEST_FRAMES];
    rules_bytes_t delta[GUEST_FRAMES];
    uint64_t sum[GUEST_FRAMES];
} guest_shown_t;

typedef struct {
    model_t m;
    model_call_t calls[GUEST_FRAMES][GUEST_ACTORS][GUEST_CALLS];
    uint64_t made[PLAYED_MADE];
    uint32_t made_count;
    uint32_t joins;
    guest_shown_t shown[2];
} guest_t;

/* T0 is a type of the tables with no reference, and 2 others hold a list. */
static void draw_types(guest_t *s, rules_rng_t *r)
{
    char all[32] = "0";
    uint32_t lists;

    do {
        s->m.plan.count = 0;
        lists = 0;
        model_draw_types(&s->m, r);
        for (uint32_t i = 1; i < s->m.type_count; i++)
            lists += s->m.types[i].l->list != 0;
    } while (lists < 2 || s->m.types[0].l->ref[0]);
    for (uint32_t i = 1; i < s->m.type_count; i++)
        snprintf(all + strlen(all), 4, ",%u", i);
    plan_add(&s->m.plan, "o 2 0.1.1 - %s -", all);
    plan_add(&s->m.plan, "a 1 %s", all);
    plan_add(&s->m.plan, "a %u %s", 1 + rules_below(r, 2), all);
}

/* A list comes, goes, or gets another room. */
static void draw_list(const model_t *m, rules_rng_t *r, uint32_t *w)
{
    static const uint32_t KINDS[6] = { PLAYED_ATTACH, PLAYED_ATTACH,
        PLAYED_ATTACH, PLAYED_RESIZE, PLAYED_RESIZE, PLAYED_DETACH };

    do
        w[2] = 1 + rules_below(r, m->type_count - 1);
    while (!m->types[w[2]].l->list);
    w[0] = KINDS[rules_below(r, 6)];
    w[1] = m->types[w[2]].storage == BRIDGE_SINGLETON ? 0
        : 1 + rules_below(r, m->planned - 1);
    w[3] = 1 + rules_below(r, w[0] == PLAYED_RESIZE ? 40 : 5000);
}

/*
** Only the first actor makes the observer run, 1 time in each frame: so the
** guest knows how often each actor ran before it came. For that, nobody else
** names the first entity.
*/
static void draw_call(guest_t *s, rules_rng_t *r, uint32_t actor, uint32_t *w)
{
    uint32_t planned;
    bool fits;

    do {
        planned = s->m.planned;
        fits = true;
        if (planned > 5 && rules_below(r, 2))
            draw_list(&s->m, r, w);
        else
            fits = model_draw_call(&s->m, r, w);
        fits = fits && (w[0] == PLAYED_SPAWN || w[1] != 1)
            && (!actor || (w[0] != PLAYED_CLONE
                && (w[2] || w[0] == PLAYED_SPAWN
                    || w[0] == PLAYED_DESTROY)));
        if (!fits)
            s->m.planned = planned;
    } while (!fits);
}

static void draw_calls(guest_t *s, rules_rng_t *r)
{
    model_call_t *c;

    s->m.planned = 2;
    for (uint32_t i = 0; i < GUEST_FRAMES * GUEST_ACTORS; i++) {
        c = s->calls[i / GUEST_ACTORS][i % GUEST_ACTORS];
        for (uint32_t k = 0; k < GUEST_CALLS; k++)
            draw_call(s, r, i % GUEST_ACTORS, c[k].w);
        if (i % GUEST_ACTORS)
            continue;
        if (!i)
            c[0] = (model_call_t){ { PLAYED_SPAWN, 0, 0, 0 } };
        c[!i] = (model_call_t){ { PLAYED_ATTACH, 1, 0, 1 + rules_below(r,
            5000) } };
    }
}

/* The calls from a frame on, and the entities of before. */
static plan_t make_plan(const guest_t *s, uint32_t from)
{
    plan_t p = s->m.plan;
    char line[PLAN_LINE];
    int at;

    for (uint32_t i = 0; from && i < s->made_count; i++) {
        at = i % GUEST_LINE ? at : snprintf(line, sizeof(line), "i ");
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u.%u",
            i % GUEST_LINE ? "," : "", (uint32_t)(s->made[i] >> 32),
            (uint32_t)s->made[i]);
        if (i % GUEST_LINE == GUEST_LINE - 1 || i + 1 == s->made_count)
            plan_add(&p, "%s", line);
    }
    for (uint32_t i = from * GUEST_ACTORS; i < GUEST_FRAMES * GUEST_ACTORS;
        i++) {
        at = snprintf(line, sizeof(line), "c %u %u ", i % GUEST_ACTORS,
            i / GUEST_ACTORS - from + 1);
        for (uint32_t k = 0; k < GUEST_CALLS * PLAYED_WORDS; k++)
            at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u",
                k ? "," : "", s->calls[i / GUEST_ACTORS][i % GUEST_ACTORS]
                [k / PLAYED_WORDS].w[k % PLAYED_WORDS]);
        plan_add(&p, "%s", line);
    }
    return (p);
}

static void hear_ids(guest_t *s)
{
    const plan_record_t *k = plan_heard.r;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(k[i].text, "made") && s->made_count < PLAYED_MADE)
            s->made[s->made_count++] = (uint64_t)k[i].arg[0] << 32
                | k[i].arg[1];
}

/* Runs a frame, and keeps what the world shows after its barrier. */
static bool run_frame(guest_t *s, uint32_t k, uint32_t frame,
    bridge_world_t *w)
{
    guest_shown_t *n = &s->shown[k];
    const int64_t since = bridge_read_tick(w);
    bool ok;

    plan_forget();
    ok = !bridge_run_phase(w, "update");
    if (!k && frame < s->joins)
        hear_ids(s);
    n->image[frame] = rules_take(w, -1);
    n->delta[frame] = rules_take(w, since);
    return (ok && n->image[frame].len > 0 && n->delta[frame].len > 0
        && !bridge_checksum(w, &n->sum[frame]));
}

/* World 0 runs each frame. World 1, the guest, takes the image of it. */
static bool run_world(guest_t *s, uint32_t k, rules_try_t *t)
{
    const uint32_t from = k ? s->joins : 0;
    const plan_t p = make_plan(s, from);
    const rules_bytes_t b = s->shown[0].image[s->joins - 1];
    plan_world_t w = { .wide = true, .roomy = true };
    bool ok = !plan_open(&w) && !plan_load(&w, &p, &MODULE)
        && (!k || !bridge_apply_image(w.h.w, b.at, (uint64_t)b.len));

    for (uint32_t i = from; ok && i < GUEST_FRAMES; i++)
        ok = run_frame(s, k, i, w.h.w);
    if (!ok)
        ok = kept_fail(t, "%s failed: %s", k ? "the guest" : "the world",
            plan_heard.error);
    plan_close(&w);
    return (ok);
}

/* A new world takes the image of world 0, then the first delta of the guest. */
static bool carry(const guest_t *s, rules_try_t *t)
{
    const plan_t p = make_plan(s, s->joins);
    const rules_bytes_t b = s->shown[0].image[s->joins - 1];
    const rules_bytes_t d = s->shown[1].delta[s->joins];
    plan_world_t w = { .wide = true, .roomy = true };
    rules_bytes_t n = {};
    bool ok = !plan_open(&w) && !plan_load(&w, &p, &MODULE)
        && !bridge_apply_image(w.h.w, b.at, (uint64_t)b.len)
        && !bridge_apply_image(w.h.w, d.at, (uint64_t)d.len);

    if (!ok)
        ok = kept_fail(t, "the first delta failed: %s", plan_heard.error);
    else {
        n = rules_take(w.h.w, -1);
        ok = rules_same(s->shown[0].image[s->joins], n, t,
            "the first delta of the guest");
    }
    plan_close(&w);
    free(n.at);
    return (ok);
}

static bool judge(const guest_t *s, rules_try_t *t)
{
    const guest_shown_t *n = s->shown;
    bool ok = true;
    char when[64];

    for (uint32_t i = s->joins; ok && i < GUEST_FRAMES; i++) {
        snprintf(when, sizeof(when), "the guest of frame %u after frame %u",
            s->joins, i);
        ok = rules_same(n[0].image[i], n[1].image[i], t, when)
            && (i == s->joins || rules_same(n[0].delta[i], n[1].delta[i], t,
                when))
            && (n[0].sum[i] == n[1].sum[i] || kept_fail(t, "%s: the "
                "checksums differ", when));
    }
    return (ok);
}

bool rules_guest(rules_try_t *t)
{
    static guest_t s;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 137 };
    bool ok;

    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    memset(&s, 0, sizeof(s));
    draw_types(&s, &r);
    draw_calls(&s, &r);
    s.joins = 1 + rules_below(&r, GUEST_FRAMES - 1);
    ok = run_world(&s, 0, t) && run_world(&s, 1, t) && judge(&s, t)
        && carry(&s, t);
    for (uint32_t i = 0; i < 2 * GUEST_FRAMES; i++) {
        free(s.shown[i / GUEST_FRAMES].image[i % GUEST_FRAMES].at);
        free(s.shown[i / GUEST_FRAMES].delta[i % GUEST_FRAMES].at);
    }
    return (ok);
}
