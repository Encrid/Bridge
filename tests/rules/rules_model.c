/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_model.h"

static const char ME[] = "pa:one@0.1.0";

/* The world keeps an empty table for 1 to 3 barriers. */
static void set_model(host_t *h, void *ud)
{
    const model_t *m = ud;

    h->cfg.threads = 4;
    h->cfg.table_keep = 1 + m->type_count % 3;
}

/* The slices of 1 of 2 modules share a batch with its exclusive systems. */
static bool open_one(model_t *m, plan_world_t *w)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT, .split = m->type_count % 2 ? 4 : 1 };

    w->set = set_model;
    w->ud = m;
    w->wide = true;
    w->roomy = true;
    return (!plan_open(w) && !plan_load(w, &m->plan, &me));
}

/* Opens a world with a random plan, and a peer of it. */
bool model_open(model_t *m, rules_rng_t *r, rules_try_t *t)
{
    char name[8] = "pa:T0";

    *m = (model_t){ .count = 1, .named = 1, .spared = 1 };
    m->now[0].state = MODEL_ALIVE;
    model_draw_types(m, r);
    model_draw_watchers(m, r);
    model_draw_calls(m, r);
    model_draw_systems(m, r);
    if (!open_one(m, &m->peer) || !open_one(m, &m->w))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t k = 0; k < m->type_count; k++) {
        name[4] = (char)('0' + k);
        m->types[k].type = plan_find_type(m->w.h.w, name);
    }
    return (true);
}

/* Takes the ids that the module says it made in the frame. */
void model_hear_ids(uint64_t made[PLAYED_MADE], uint32_t *count)
{
    const plan_record_t *k = plan_heard.r;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(k[i].text, "made") && *count < PLAYED_MADE)
            made[(*count)++] = (uint64_t)k[i].arg[0] << 32 | k[i].arg[1];
}

static void next_barrier(model_t *m, bool observed)
{
    model_end(m);
    for (uint32_t i = 0; observed && i < m->watcher_count; i++)
        m->watchers[i].told_from = m->watchers[i].told_count;
    model_begin(m);
}

/* Counts the entities that there are when the barrier of actor a comes. */
static void foresee(model_t *m, uint32_t f, uint32_t a)
{
    const uint32_t *w;

    if (a && !m->alone[a - 1])
        return;
    m->soon = m->count;
    for (uint32_t i = 0; i < (MODEL_ACTORS - a) * MODEL_CALLS; i++) {
        w = m->calls[f][a + i / MODEL_CALLS][i % MODEL_CALLS].w;
        if (m->alone[a + i / MODEL_CALLS])
            return;
        m->soon += w[0] == PLAYED_SPAWN ? 1 : 0;
        m->soon += w[0] == PLAYED_CLONE ? w[2] : 0;
    }
}

/*
** Follows the calls of a frame. An exclusive actor applies each call at
** once, between 2 barriers. The last barrier applies the others together.
** An observer runs at a barrier, and not at an apply.
*/
static void follow_frame(model_t *m, uint32_t f)
{
    model_begin(m);
    for (uint32_t a = 0; a < MODEL_ACTORS; a++) {
        foresee(m, f, a);
        for (uint32_t c = 0; c < MODEL_CALLS; c++) {
            if (m->alone[a])
                next_barrier(m, !c);
            model_call(m, m->calls[f][a][c].w);
            if (m->alone[a] && c + 1 == MODEL_CALLS)
                next_barrier(m, true);
        }
    }
    next_barrier(m, true);
}

/* Holds each read of the host against the model. */
static bool judge_host(model_t *m, rules_rng_t *r, rules_try_t *t)
{
    bool ok = model_judge(m, t) && model_judge_sent(m, true, t)
        && model_judge_tables(m, t) && kept_usage(&m->w.h, &m->most, t);

    for (uint32_t k = 0; ok && k < m->type_count; k++)
        if (m->types[k].storage != BRIDGE_TABLE
            && m->types[k].storage != BRIDGE_TOGGLE
            && m->types[k].storage != BRIDGE_MESSAGE)
            ok = model_judge_cells(m, k, t);
    for (uint32_t i = 0; ok && i < 4; i++)
        ok = model_judge_match(m, r, t);
    return (ok);
}

/* Forgets what the world said, and what the model says, before a step. */
static void forget(model_t *m)
{
    plan_forget();
    m->held_count = 0;
    m->sent_count = 0;
    m->strays = 0;
    m->strays_most = 0;
    m->barred = 0;
    for (uint32_t i = 0; i < m->watcher_count; i++) {
        m->watchers[i].told_count = 0;
        m->watchers[i].told_from = 0;
    }
}

/* The peer took the delta of the step, so it holds each value too. */
static bool judge_peer(model_t *m, rules_try_t *t)
{
    const plan_world_t w = m->w;
    bool ok;

    m->w = m->peer;
    ok = model_judge(m, t);
    m->w = w;
    return (ok || (printf("world: seed %llu: it is the peer\n",
        (unsigned long long)t->seed), false));
}

/* Runs the actors, or writes edits of the host, and judges the world. */
static bool try_step(model_t *m, bool writes, rules_rng_t *r, rules_try_t *t)
{
    const int64_t since = bridge_read_tick(m->w.h.w);

    if (!kept_carry(&m->w, &m->peer, -1, t))
        return (false);
    forget(m);
    if (!model_switch(m, r, t))
        return (false);
    if (writes && !model_write(m, ME, r, t))
        return (false);
    if (!writes) {
        if (bridge_run_phase(m->w.h.w, "update"))
            return (kept_fail(t, "the phase failed: %s", plan_heard.error));
        model_hear_ids(m->made, &m->named);
        m->names_dead = false;
        follow_frame(m, m->frame);
        inputs_settle_doubt(m->names_dead);
        if (!model_judge_sent(m, false, t)
            || !kept_usage(&m->w.h, &m->most, t))
            return (false);
        if (bridge_run_phase(m->w.h.w, "present"))
            return (kept_fail(t, "no present: %s", plan_heard.error));
    }
    return (model_judge_said(m, t) && (writes || model_judge_systems(m, t))
        && judge_host(m, r, t)
        && kept_carry(&m->w, &m->peer, since, t) && judge_peer(m, t));
}

/*
** The host spawns entities, more than the world holds ready, and writes edits
** of the last ones, and of all.
*/
static bool write_more(model_t *m, rules_rng_t *r, rules_try_t *t)
{
    uint64_t ids[MODEL_MORE];
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3 * MODEL_MORE; i++) {
        if (i % MODEL_MORE == 0 && bridge_spawn(m->w.h.w, ME, ids,
            MODEL_MORE))
            return (kept_fail(t, "no spawn: %s", plan_heard.error));
        m->made[m->count] = ids[i % MODEL_MORE];
        model_spawn(m);
    }
    for (uint32_t i = 0; ok && i < 3 * MODEL_FRAMES; i++) {
        m->spared = i % 3 ? m->count - (i % 3 == 1 ? 24 : 6) : 1;
        ok = try_step(m, true, r, t);
    }
    return (ok);
}

/* Each entity past the index of the image is dead. */
static bool judge_dead(model_t *m, const model_t *later, rules_bytes_t image,
    rules_try_t *t)
{
    bridge_edit_t e = { .kind = BRIDGE_EDIT_DESTROY };
    uint32_t dead = 0;
    uint32_t high;
    uint64_t at;

    (void)rules_section(image, 2, &at);
    memcpy(&high, image.at + at + 16, 4);
    for (uint32_t i = m->count; i < later->count; i++) {
        e.id = later->made[i];
        if ((uint32_t)e.id < high)
            continue;
        dead++;
        if (bridge_write(m->w.h.w, ME, &e, 1) != BRIDGE_WRITE_SKIPPED)
            return (kept_fail(t, "an entity past the image is alive"));
    }
    m->past += dead;
    return (true);
}

static bool return_to(model_t *m, const model_t *later, rules_bytes_t image,
    rules_try_t *t)
{
    for (uint32_t i = 0; i < 2; i++) {
        if (bridge_apply_image(m->w.h.w, image.at, (uint64_t)image.len))
            return (kept_fail(t, "no way back: %s", plan_heard.error));
        if (!i && !judge_dead(m, later, image, t))
            return (false);
    }
    return (true);
}

/*
** The world takes its own image again after more writes, and the same writes
** make the same world of it, though more entities lived in between.
*/
static bool go_back(model_t *m, rules_rng_t *r, rules_try_t *t)
{
    static model_t was;
    static model_t later;
    const rules_rng_t draws = *r;
    rules_bytes_t image = rules_take(m->w.h.w, -1);
    rules_bytes_t last[2] = {};
    bool ok = true;

    was = *m;
    for (uint32_t i = 0; ok && i < 2; i++) {
        *r = draws;
        *m = was;
        ok = (!i || return_to(m, &later, image, t))
            && !bridge_run_phase(m->w.h.w, "present") && write_more(m, r, t);
        later = *m;
        was.past = m->past;
        was.again = m->again;
        was.lost = m->lost;
        last[i] = rules_take(m->w.h.w, -1);
    }
    ok = ok && rules_same(last[0], last[1], t, "the same writes again");
    free(image.at);
    free(last[0].at);
    free(last[1].at);
    return (ok);
}

/* Prints the plan of a world that fails, for the reader. */
static void show(const model_t *m, uint32_t world, const rules_try_t *t)
{
    const model_watcher_t *k;

    printf("world: seed %llu, world %u, frame %u:\n",
        (unsigned long long)t->seed, world, m->frame);
    for (uint32_t i = 0; i < m->plan.count; i++)
        printf("world: %s\n", m->plan.lines[i]);
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        printf("world: is '%s' %u %u of '%s'\n", plan_heard.r[i].text,
            plan_heard.r[i].arg[0], plan_heard.r[i].arg[1],
            plan_heard.r[i].system);
    for (uint32_t i = 0; i < MODEL_WATCHERS * MODEL_TOLD; i++) {
        k = &m->watchers[i / MODEL_TOLD];
        if (i % MODEL_TOLD < k->told_count)
            printf("world: must %u: %u %u, held %u %u%s\n", i / MODEL_TOLD,
                k->told[i % MODEL_TOLD].events,
                (uint32_t)m->made[k->told[i % MODEL_TOLD].e],
                k->told[i % MODEL_TOLD].held, k->told[i % MODEL_TOLD].value,
                k->told[i % MODEL_TOLD].loose ? " loose" : "");
    }
}

/*
** A world holds what the calls of its modules make of it, and tells its
** observers so: docs/extern/bridge_abi.h.md, from *spawn* to *clone*. A
** model follows the same calls, over random types, storage layouts, policies
** and values, and the 2 are the same after each frame. A peer that takes the
** delta of the frame is the same too.
*/
bool rules_model(rules_try_t *t)
{
    static model_t m;
    rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
    static uint32_t dark;
    static uint32_t past;
    static uint32_t again;
    static uint32_t lost;
    uint32_t early = 0;
    bool ok = true;

    inputs_name_dead();
    for (uint32_t i = 0; ok && i < 8; i++) {
        ok = model_open(&m, &r, t);
        for (m.frame = 0; ok && m.frame < MODEL_FRAMES; m.frame++)
            ok = try_step(&m, false, &r, t) && try_step(&m, true, &r, t);
        ok = ok && go_back(&m, &r, t);
        if (!ok)
            show(&m, i, t);
        early += m.reached[PLAYED_CALLS];
        dark += m.dark;
        past += m.past;
        again += m.again;
        lost += m.lost;
        plan_close(&m.w);
        plan_close(&m.peer);
    }
    printf("world: seed %llu: %u early destroys\n",
        (unsigned long long)t->seed, early);
    rules_need("a clone of a toggle that is off", dark);
    rules_need("an entity past the index of an image", past);
    rules_need("an event that an observer which is off does not hear", lost);
    rules_need("a toggle that is off and comes back in 1 barrier", again);
    return (ok);
}
